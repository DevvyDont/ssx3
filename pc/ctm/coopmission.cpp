// pc/ctm/coopmission.cpp: online Conquer the Mountain, co-op Big Challenges: both riders at once, credited to both
// (round K10, 2026-12-21; docs/online/CTM3_TECH.md 8.2 and 11 (shared credit); CTM.md 2.5, CTM4b). Host build only;
// behind the race descriptor's "career 2" (a co-op world: rider 0 on the host's career in profile 0, rider 1 on the
// partner's in profile 1): without it every hook here answers "not handled" and nothing changes.
//
// The game runs one Big Challenge at a time for one human (S6, S23): cWScriptMan holds one mission state
// (cWScriptManState: the rider (Being), the HUD's goals and values, the 32-event list the riders' jumps, landings,
// tricks, wipeouts, resets and collisions fill, the menu queue; plus LocalMissionId / Cmd / CmdId), creates no mission
// process with two humans and answers no mission command (S23). Here, in a co-op world:
//  - Two banks of that state, one per rider, with its own running processes (the manager's ActiveList head): the
//    manager holds rider 0's bank at rest; rider k's is put in while rider k is updated (hook ai_rider: its events,
//    its collide scripts, a trigger's offer land in its bank) and while the world scripts' update runs for it (hook
//    career_missions_update runs cWScriptMan::update once per bank: its local mission command, its events to its own
//    processes, its processes' updates). A bank's Being is its rider: a mission's scripts, gates, height and clock
//    read their owner, and a timer-driven pass pays its owner (missionPass pays Riders[Being]).
//  - Both one-player gates open (setupMissions with two humans: career_missions_setup; doMissionCmd's commands:
//    career_mission_cmd's force), and a question about a mission (ready, locked, available, completed, show the
//    icon, the last of its chain) reads the asking rider's own record (S1): a mission's task its bank's rider, a
//    collide script the collider, a command its context.
//  - Icons per local rider (probe P3b: a challenge's world-update script hides its two icon instances and makes them
//    again when IsShowIcon says so; the icons' focus scripts ask too): the shared world's questions answer for both
//    (an icon is made when either rider is free and its career shows it), and each screen hides the icons its own
//    rider's career does not show, or all while that rider runs a challenge (PcCtmMissionIconHidden, drawing only).
//    A rider's offer of a challenge its own career shows no icon for is dropped.
//  - updateWorld skips a mission either rider runs (career_mission_skip; the game skips its local one only).
//  - The offer (the trigger's menu entry) does not pause the shared world (S7): the banks' menu queues are taken at
//    the tick's end into an offer per rider (simulation state); the owner's machine shows a card (and plays the game's
//    offer chime), its answer is a career command the server schedules at a tick (kPcCtmCmdMissionAt; a client that
//    ran past it rolls back), and the answer runs as the game's own overlay's does (the offer's id as LocalMissionId,
//    startLocalMission or cancelLocalMission) in the owner's bank. A failed challenge (the menu queue's fail entry) fails in its owner's bank as the game's updateUI fails it,
//    then the retry card is that rider's offer (round K10b): Cross restarts the challenge as the failed card's "yes"
//    does (restartLocalMission), Triangle or 60 s gives it up as its "no" does (cancelLocalMission).
//  - Credit to both (CTM3_TECH.md 11, shared credit; hook career_mission_end): a pass completes the challenge in each
//    record that lacks it and pays that career's rider in full (flagEventMissionSuccess, with that career's award
//    targets, K9's banks), unlocks the next challenge of its chain in each record, and runs the pass script and the
//    world's update once; a fail makes it available again in its owner's record only. The partner's alert ("Partner:
//    Big Challenge complete") shows on the partner's screen when its record was credited.
//  - The rider-along rule: a process cannot run twice, so a challenge one rider runs is not offered to the other
//    ("Partner is on this Big Challenge" on that rider's screen); the partner rides along and is credited by the pass.
// Round K10b (CTM3_TECH.md 11):
//  - The challenge's HUD per local rider: the HUD's update and its 2D pass read the shown rider's bank (hook
//    career_hud_bank in cOVStateHUD1P::onUpdate, PcCtmMissionHudBank around onRender2D): goal, count,
//    height, trick, clock and the mission indicator are each screen's own rider's (drawing only; the swap is exact).
//  - Sounds per machine (hook career_mission_sound in cSSXAudio's BigChallengeBegin, BigChallengeComplete,
//    BigChallengeFailed): a challenge's start music, pass jingle and fail sound play on the machine that shows its
//    rider (the bank the manager holds when the game calls them); the partner's machine stays silent and has the
//    partner's alert.
//  - A location change ends only the leaving rider's challenge (PcCtmMissionLocationLeft: rider 0's location start in
//    pc/ctm/world.cpp's ApplyLocation before its purge, rider 1's in ApplyPartnerLocation), as the game's give-up does
//    without the rider's reset (End, the world's update, the challenge's music ended on its machine); rider 0's purge
//    and setup keep rider 1's bank (its running processes, state, offer) and add no second process for its challenge.
//  - The banks' edge cases: a section unloaded while the other bank holds its processes (hook career_mission_section
//    in cWScriptMan::purgeSection: they are unlinked and deleted there too, a challenge among them ended); a rider
//    placed outside its pass (pc/net/freeride.cpp's finish-zone reset: PcCtmMissionEventRider) pushes its reset event
//    into its own bank; a setup with rider k's bank held is set up as the host's (logged).
//  - Mission riders' playback: the game's mission rider (cAI::MissionRiders, cAI::initMissionRiders) is the Big
//    Challenge preview's playback rider only (cPlaybackMan::startPreview / stopPreview are initMissionRiders' only
//    callers; no running challenge loads one or reads the playback); previews stay refused in a career segment (S21:
//    a world rewind), so a co-op world has no mission rider, and one loaded would be logged (PcCtmMissionTickEnd).
// Everything that decides is simulation state: one page in the rollback set and in the state hash (pointers left out
// of the hash). The cards, notices, the HUD's swap and the sounds are per machine.
// Tests (SSX3_CTM_COOP_OFFER="rider:tick:id,...", SSX3_CTM_COOP_ANSWER="yes,no,..." (each rider's offers and retry
// cards in turn), SSX3_CTM_COOP_ANSWER_DELAY, SSX3_CTM_COOP_PASS_TEST="tick0,tick1", SSX3_CTM_COOP_LEAVE=
// "rider:tick:location,...": a location start, as a Section gate's) and the log
// (SSX3_CTM_MISSION_LOG=1: the scripts' mission questions and icon calls with their context, each bank's running
// processes, the icons' drawing per screen, the HUD's bank per screen, the challenge sounds played or silent).
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "be/bedbprofile.h"
#include "be/beintnewrace.h"
#include "fe/ovstatehud.h"
#include "luno/lunovar.h"
#include "main/game.h"
#include "object/movenode.h"
#include "replay/playbackman.h"
#include "main/ssxapp.h"
#include "ui/uistate.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "wscript/missionmenuqueue.h"
#include "wscript/wscriptcache.h"
#include "wscript/wscriptman.h"
#include "wscript/wscriptmission.h"
#include "wscript/wscriptprocess.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "../net/teamui.h"
#include "../net/viewer.h"
#include "ctm.h"
#include "coophud.h"
#include "coopmission.h"
#include "world.h"

extern "C" bool cOVStateManager_pauseOverlayActive(void);
extern "C" unsigned long long HostMonotonicNs(void);
extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atoi(const char* s);
extern void* cWScriptMan_TheWScriptMan;
extern cBECharProfileDB cBELibrary_profileLib[][10];    // be/belibrary, [3][10]: players 1, 2, the computers
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBEMissionInterface_getMissionIdx(void* self, int id) __asm__("getMissionIdx__C19cBEMissionInterfaceUi");
extern "C" unsigned int cBEMissionInterface_getNextMissionID(void* self, int id)
    __asm__("getNextMissionID__C19cBEMissionInterfaceUi");
extern "C" int cBEMissionInterface_getDiffLevel(void* self, int id) __asm__("getDiffLevel__C19cBEMissionInterfaceUi");
extern "C" unsigned short* cBEMissionInterface_getMissionShortDesc(void* self, int id)
    __asm__("getMissionShortDesc__19cBEMissionInterfacei");
extern "C" int cBEEconInterface_getMissionCash(void* econ, int level) __asm__("getMissionCash__C16cBEEconInterfacei");
extern "C" int cBENewRaceInterface_getLocationPeak1();         // (the race's location: no interface argument)
extern "C" void cRider_flagEventMissionSuccess(void* rider, int peak, int money)
    __asm__("flagEventMissionSuccess__6cRiderii");
extern "C" void cWScriptMan_runScriptCode(void* wm, void* process, const char* code)
    __asm__("runScriptCode__11cWScriptManP15cWScriptProcessPCc");
extern "C" void cWScriptMan_updateWorld(void* wm) __asm__("updateWorld__11cWScriptMan");
extern "C" void cWScriptMan_addProcess1(void* self, int section, void* def, int key, bool front)
    __asm__("addProcess__11cWScriptManUiPC19tWScriptMissionDataib");
extern "C" void cProcessList_deleteAll(void* list) __asm__("deleteAll__12cProcessList");
extern "C" void cPlaybackMan_purgeLocation(void* pb) __asm__("purgeLocation__12cPlaybackMan");
extern "C" void cReplay_reset(void* replay) __asm__("reset__7cReplay");
extern "C" void cReplay_startRace(void* replay) __asm__("startRace__7cReplay");
extern "C" int PcNetSessionOn(void);                    // pc/net/netgame.cpp
extern "C" int PcNetConfirmedTick(void);                // an online client's confirmed tick (else INT_MAX)
extern "C" int PcNetIsServer(void);
extern "C" int PcNetCareerSend(int slot, int kind, int arg, int seq, int tick);
extern "C" int PcRollbackRequest(int aiTick);
extern "C" void PcHook_career_awards(int aiIndex, int on);  // pc/ctm/coop.cpp: a career's award targets (K9)
extern "C" void* cAudioInterface_bxAudio() __asm__("bxAudio__15cAudioInterface");
extern "C" void cSSXAudio_BigChallengeFailed(void* audio, bool keep) __asm__("BigChallengeFailed__9cSSXAudiob");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cInput_getState(void* input, int state) __asm__("cInput_getState__FPvi");     // input/input.h (as pause.cpp)

namespace {

enum {
    kRiders = 2,                    ///< rider k = slot k = profile k in a co-op world (K9)
    kOfferTicks = 3600,             ///< an offer not answered in 60 s is declined (round COCHAL: 15 s before the rider
                                    ///< stood still for it)
    kLeadTicks = 30,                ///< the server schedules an answer this far ahead (its echo's way to the clients)
    kCmds = 160,                    ///< answers kept per process (applied in re-runs too)
    kResend = 6, kSends = 20,       ///< a command's (and an echo's) resends: every 6 frames, 20 times
    kSeen = 64,                     ///< SSX3_CTM_MISSION_LOG: (process, function) pairs logged once
    kIcons = 1024,                  ///< Big Challenge icon instances known (a hash table; 88 challenges, up to 4 each)
    kObjects = 192,                 ///< round COCHAL: a running challenge's own objects (the most: 156)
    kSendsOpen = 8,                 ///< commands (or echoes) being resent at once
    kMakeObject = 0,                ///< the world scripts' C functions MakeObjectFunc, MakeDebounceFunc, MakeDeadFunc,
    kMakeDebounce = 1,              ///< MakeAnimObjectFunc, HideInstanceFunc, ShowInstanceFunc, CheckGateFunc
    kMakeDead = 2,
    kMakeAnimObject = 3,
    kHideInstance = 29,
    kShowInstance = 58,
    kCheckGate = 107,
    kActAnswer = 0,                 ///< a command: a card's answer
    kActRestart = kPcCtmMissionRestart, ///< round COCHAL: the pause menu's Restart Challenge, Quit Challenge
    kActQuit = kPcCtmMissionQuit,
    kUiNext = 122,                  ///< the UI's input states (cFEInput::isNext: Cross; isPrevious: Triangle)
    kUiPrevious = 123,
    kUiStart = 112,                 ///< Start, in a menu and in the ride (input/input.h kIS_UIStart, kIS_MenuButton)
    kMenuButton = 60,
    kOfferStart = 0,                ///< an offer's kind: the trigger's offer (Start / Decline)
    kOfferRetry = 1,                ///< round K10b: the failed card's (Retry / Give up)
    kSoundBegin = 0, kSoundComplete = 1, kSoundFailed = 2   ///< career_mission_sound's kinds
};

/** One rider's mission state: the manager's cWScriptManState, its local mission and its running processes. */
struct Bank {
    cWScriptManState state;         ///< (the manager's base: copied as the class, never as its bytes)
    unsigned int localId;           ///< LocalMissionId: the challenge it runs (or is starting), -1 none
    int localCmd;                   ///< LocalMissionCmd
    unsigned int localCmdId;        ///< LocalMissionCmdId
    cWScriptProcess* active;        ///< ActiveList.List: its running processes (left out of the hash: a pointer)
};

/** Simulation state: restored with the game by the rollback (PcCtmMissionRollRange). */
struct MSim {
    int on;
    int ready;                      ///< the banks set up (the location's missions, career_missions_setup)
    int cur;                        ///< the bank the manager holds (0 at rest)
    int offer[kRiders];             ///< the challenge offered to rider k (-1 none)
    int offerTick[kRiders];
    int serial[kRiders];            ///< rider k's offers so far (an answer names its offer)
    int along[kRiders];             ///< the last challenge rider k was told the partner runs (-1 none)
    int passes[kRiders], fails[kRiders], credits[kRiders];  ///< this segment: passes by owner, fails, credits by career
    int offerKind[kRiders];         ///< round K10b: rider k's open offer's kind (kOfferStart, kOfferRetry)
    int retries[kRiders], ended[kRiders];   ///< round K10b: retries by owner; challenges ended by a location change or
                                            ///< an unloaded section
    // round COCHAL: the objects of each rider's challenge (gates, targets, pickups): what its own scripts make or show
    unsigned int objId[kRiders];    ///< the challenge they are of (theirs while it runs)
    int objs[kRiders], gates[kRiders];      ///< how many; 1 when it counts gates (a gate passed stays)
    unsigned int obj[kRiders][kObjects];
    Bank bank[kRiders];
} __attribute__((aligned(4096)));
MSim sM;

/** An answer to apply at a race tick (kept per process: a rollback's re-run applies it again). */
struct Cmd {
    int tick, slot, yes, serial, seq, act;
};

/** A command (a client's) or an echo (the server's) being resent. */
struct Send {
    int kind, arg, seq, tick, sends, frames;
};

/** Per process (never rolled back). */
struct MCfg {
    int on;
    int inUpdate;                   ///< career_missions_update's own calls of cWScriptMan::update
    Cmd cmd[kCmds];
    int cmds;
    int srvSeq;                     ///< the server: its decided answers' sequence
    Send send[kSendsOpen];          ///< the commands or echoes being sent (kind 0: a free place)
    int seq;                        ///< a client's commands' sequence
    int lastSeq[kRiders];           ///< the server: the newest command taken per slot
    // tests and the log
    const char* answerTest;         ///< SSX3_CTM_COOP_ANSWER="yes,no,...": rider k's offers answered in turn
    int answered[kRiders];
    int answeredSerial[kRiders];    ///< the offer this machine answered last (one answer per offer)
    int keyHeld;                    ///< the card's Cross or Triangle still held
    unsigned long long shownNs;     ///< round COCHAL: the card was drawn then (CardShown)
    int answerDelay;                ///< frames an offer shows before the test's answer (SSX3_CTM_COOP_ANSWER_DELAY)
    int lead;                       ///< the server's lead (kLeadTicks; SSX3_CTM_COOP_LEAD, a test of the late echo)
    int passTest[kRiders];          ///< SSX3_CTM_COOP_PASS_TEST="tick0,tick1": rider k's running challenge passed then
    int offerTest[8][3], offerTests;    ///< SSX3_CTM_COOP_OFFER="rider:tick:id,...": offers made then (as triggers do)
    int leaveTest[8][3], leaveTests;    ///< round K10b: SSX3_CTM_COOP_LEAVE="rider:tick:location,...": that rider's
                                        ///< location start then (as a Section gate's Activate: PcCtmWorldActivate)
    signed char stood[kRiders][kObjects];   ///< round COCHAL, the log's: an object in the world before its challenge
    int log;                        ///< SSX3_CTM_MISSION_LOG=1: the world scripts' mission calls (probe P3b)
    unsigned int worldCtx;          ///< the mission whose world-update script runs (the log's), -1 none
    unsigned int seenProc[kSeen];
    int seenFunc[kSeen], seen;
    unsigned int activeLogged[kRiders][8];
    int activeLoggedN[kRiders];
    unsigned int iconRid[kIcons];   ///< the Big Challenge icons' instances (the world-update scripts' MakeObject; 0:
    unsigned int iconId[kIcons];    ///< a free place) and their challenges: icons per local rider
    signed char iconHidden[kIcons]; ///< the log's: the last drawing decision per icon (-1 none yet)
    int iconRider;                  ///< the rider a world script's IsShowIcon answered for (its next questions')
    // round K10b (per machine)
    int hudWas;                     ///< the bank held before career_hud_bank's swap (-1: no swap open)
    int eventWas;                   ///< the bank held before career_event_rider's swap (-1: none open)
    int soundOwner;                 ///< a challenge's rider for the sound hook when its bank is not held (-1: the held)
    unsigned int hudLogged;         ///< the log's: the challenge the HUD last showed
    int missionRiders;              ///< mission riders seen loaded (a co-op world never has one: logged once)
};
MCfg sC;

cWScriptMan* WM()
{
    return (cWScriptMan*)cWScriptMan_TheWScriptMan;
}

bool On()
{
    return sM.on && PcCtmCoop() && PcCtmWorldOn() && WM();
}

bool First()
{
    return !PcRollbackResimulating();
}

int Tick()
{
    return PcRaceTick();
}

void* Iface(int kind)
{
    return cBE_getInterface_Fv(cBE_getBE(), kind);
}

cBECharProfileDB* Record(int p)
{
    const int ch = PcCtmCareerCharacter(p);
    return p >= 0 && p < kRiders && ch >= 0 ? &cBELibrary_profileLib[p][ch] : 0;
}

/** The mission flags of challenge @p id in career @p p's record (null: none). */
tBEMissionFlags* Flags(int p, unsigned int id)
{
    cBECharProfileDB* r = Record(p);
    if (!r || id == 0xFFFFFFFFu)
        return 0;
    const int i = cBEMissionInterface_getMissionIdx(Iface(10), (int)id);
    return i >= 0 && i < 88 ? &r->mMissions[i] : 0;
}

int Question(int cmd, unsigned int id, int p);
unsigned int LocalOf(int b);
bool Runs(int b, unsigned int id);

/** Round COCHAL: challenges @p a and @p b are of one chain (each one's next: the bronze, silver and gold of it). */
bool SameChain(unsigned int a, unsigned int b)
{
    for (int turn = 0; turn < 2; turn++) {
        unsigned int id = turn ? b : a;
        for (int guard = 0; id != 0xFFFFFFFFu && guard < 8; guard++) {
            if (id == (turn ? a : b))
                return true;
            id = cBEMissionInterface_getNextMissionID(Iface(10), (int)id);
        }
    }
    return false;
}

/**
 * Rider @p b's running challenge takes challenge @p id: the same one (a process cannot run twice), or, round COCHAL,
 * another of its chain whose objects are the same ones and are used up (hit, picked up): the two would take them from
 * each other. Gates stay as they are passed: both riders can run a chain's gate challenges at once.
 */
bool Taken(int b, unsigned int id)
{
    const unsigned int run = LocalOf(b);
    return run == id || (run != 0xFFFFFFFFu && sM.objId[b] == run && sM.objs[b] > 0 && !sM.gates[b]
                         && SameChain(run, id));
}

/** Round COCHAL: instance @p rid is one of the objects of the challenge rider @p b runs now. */
bool Uses(int b, unsigned int rid)
{
    if (!sM.objs[b] || !Runs(b, sM.objId[b]))
        return false;
    for (int i = 0; i < sM.objs[b]; i++)
        if (sM.obj[b][i] == rid)
            return true;
    return false;
}

/** Round COCHAL (the log's): instance @p rid is loaded and not hidden. */
bool InWorld(unsigned int rid)
{
    const tInstanceRecord* inst = WM()->World->getInstanceResource(rid);
    const cInstanceNode* node = inst ? inst->m_pActiveNode : 0;
    return inst && !(node && node->isType(ATYPE_HIDE));
}

/** Round COCHAL: challenge @p id (the held bank's) makes or shows instance @p rid (simulation state). */
void NoteObject(unsigned int id, unsigned int rid, bool gate)
{
    const int b = sM.cur;
    if (sM.objId[b] != id) {
        sM.objId[b] = id;
        sM.objs[b] = sM.gates[b] = 0;
    }
    if (gate) {
        sM.gates[b] = 1;
        return;
    }
    for (int i = 0; i < sM.objs[b]; i++)
        if (sM.obj[b][i] == rid)
            return;
    if (sC.log && sM.objs[b] < kObjects)
        sC.stood[b][sM.objs[b]] = InWorld(rid);
    if (sM.objs[b] < kObjects)
        sM.obj[b][sM.objs[b]++] = rid;
    else if (First())
        HostLog("ctm", "co-op: Big Challenge %u has more than %d objects: FAILED to keep %#x", id, kObjects, rid);
}

void Store(int b)
{
    cWScriptMan* wm = WM();
    Bank& k = sM.bank[b];
    k.state = *wm;
    k.localId = wm->LocalMissionId;
    k.localCmd = wm->LocalMissionCmd;
    k.localCmdId = wm->LocalMissionCmdId;
    k.active = wm->ActiveList.List;
}

void Load(int b)
{
    cWScriptMan* wm = WM();
    const Bank& k = sM.bank[b];
    *static_cast<cWScriptManState*>(wm) = k.state;
    wm->LocalMissionId = k.localId;
    wm->LocalMissionCmd = k.localCmd;
    wm->LocalMissionCmdId = k.localCmdId;
    wm->ActiveList.List = k.active;
}

/** Rider @p b's bank into the manager (the one it held stored). */
void SwitchTo(int b)
{
    if (!sM.ready || b == sM.cur || b < 0 || b >= kRiders)
        return;
    Store(sM.cur);
    Load(b);
    sM.cur = b;
}

/** Bank @p b's local mission now (the manager's when it holds it). */
unsigned int LocalOf(int b)
{
    return b == sM.cur ? WM()->LocalMissionId : sM.bank[b].localId;
}

tMissionMenuQueue* QueueOf(int b)
{
    return b == sM.cur ? &WM()->MissionMenuQueue : &sM.bank[b].state.MissionMenuQueue;
}

cWScriptProcess* ActiveOf(int b)
{
    return b == sM.cur ? WM()->ActiveList.List : sM.bank[b].active;
}

/** Round K10b: rider @p b's bank runs a process of id @p id. */
bool Runs(int b, unsigned int id)
{
    for (const cWScriptProcess* p = ActiveOf(b); p; p = p->Next)
        if (p->ProcessId == id)
            return true;
    return false;
}

/** The notices of a co-op Big Challenge (Notify). */
enum NoticeText {
    kNoticeOnIt,                    ///< "NAME is on this Big Challenge" (the rider-along rule)
    kNoticeComplete,                ///< "NAME: Big Challenge complete" (the partner's pass credited this career)
    kNoticeEnded                    ///< "Big Challenge ended" (this rider's challenge given up or its place left)
};

/**
 * A notice for rider @p rider's machine (round K13: pc/ctm/coophud.cpp's queue, shown there once its tick is
 * confirmed): @p text with the partner's name.
 */
void Notify(int rider, NoticeText text)
{
    if (rider != PcNetViewRider() || !First())
        return;
    char partner[32], line[72];
    PcCtmPartnerName(1 - rider, partner, sizeof partner);
    if (text == kNoticeOnIt)
        snprintf(line, sizeof line, "BIG CHALLENGE|%s is on it", partner);
    else if (text == kNoticeComplete)
        snprintf(line, sizeof line, "BIG CHALLENGE|%s|_Complete", partner);
    else
        snprintf(line, sizeof line, "BIG CHALLENGE|_Ended");
    PcCtmNotice(kPcCtmNoticeMission, -1, Tick(), line);
}

/** The challenge's short description in ASCII (the offer card's). */
void MissionName(unsigned int id, char* out, int size)
{
    const unsigned short* w = cBEMissionInterface_getMissionShortDesc(Iface(10), (int)id);
    int n = 0;
    for (; w && *w && n < size - 1; w++)
        out[n++] = *w < 128 ? (char)*w : '?';
    out[n] = 0;
}

// ---- the offers and their answers ------------------------------------------------------------------------------

/** Opens offer @p kind of challenge @p id to rider @p b (simulation state: its card on that rider's machine). */
void OpenOffer(int b, unsigned int id, int kind)
{
    if (PcCtmWorldRiderParked(b))
        return;                             // round K12: a parked rider is offered nothing (it earns nothing)
    sM.offer[b] = (int)id;
    sM.offerKind[b] = kind;
    sM.offerTick[b] = Tick();
    sM.serial[b] = (sM.serial[b] + 1) & 0x7F;
    // (its card's sound is the card's, once: pc/net/teamui.cpp; round DUOUI: no chime of the game's beside it)
}

/** The trigger's offer of challenge @p id to rider @p b (its bank's menu entry). */
void Offer(int b, unsigned int id)
{
    const int other = 1 - b;
    if (LocalOf(b) != 0xFFFFFFFFu) {
        if (First())
            HostLog("ctm", "co-op: rider %d's offer of Big Challenge %u at tick %d dropped: its own %u runs", b, id,
                    Tick(), LocalOf(b));
        return;
    }
    if (PcCtmWorldRiderAuto(b))
        return;                             // round CTMDROP1: the bot is offered nothing
    if (!Question(kMissionCmd_IsShowIcon, id, b)) {
        if (First())                        // (its icon is not on that rider's screen: its own career's)
            HostLog("ctm", "co-op: rider %d's offer of Big Challenge %u at tick %d dropped: its career shows no icon",
                    b, id, Tick());
        return;
    }
    if (Taken(other, id)) {                 // the rider-along rule: one process, one owner
        sM.along[b] = (int)id;
        if (First())
            HostLog("ctm", "co-op: Big Challenge %u offered to rider %d at tick %d: the partner runs it (rider-along; "
                    "the pass credits both)", id, b, Tick());
        Notify(b, kNoticeOnIt);
        return;
    }
    if (sM.offer[b] >= 0)
        return;                             // (the first offer stands until answered)
    OpenOffer(b, id, kOfferStart);
    if (First()) {
        char name[48];
        MissionName(id, name, sizeof name);
        HostLog("ctm", "co-op: Big Challenge %u (\"%s\") offered to rider %d at tick %d (offer %d; the world runs on)",
                id, name, b, Tick(), sM.serial[b]);
    }
}

/**
 * A challenge failed in rider @p b's bank (its menu entry): failed there as the game's updateUI fails it (the Fail
 * command: the record's available flag, the fail script, the fail sound), then the retry card is rider @p b's offer.
 */
void Failed(int b, unsigned int id)
{
    cWScriptMan* wm = WM();
    const int was = sM.cur;
    SwitchTo(b);
    wm->doMissionCmd(id, kMissionCmd_Fail, b);
    wm->LocalMissionId = id;                // (the card's mission, as the game's: still the local one)
    SwitchTo(was);
    if (!PcCtmWorldRiderAuto(b))            // (round CTMDROP1: the bot's fail is not the player's: only its retry)
        sM.fails[b]++;
    OpenOffer(b, id, kOfferRetry);          // (replaces nothing: a rider running a challenge has no offer open)
    if (First())
        HostLog("ctm", "co-op: rider %d's Big Challenge %u failed at tick %d: the retry card (offer %d; the world runs "
                "on)", b, id, Tick(), sM.serial[b]);
}

/** Rider @p b's challenge @p id given up as the failed card's "no" does (its bank: cancelLocalMission). */
void GiveUp(int b, unsigned int id)
{
    cWScriptMan* wm = WM();
    const int was = sM.cur;
    SwitchTo(b);
    wm->LocalMissionId = id;
    wm->cancelLocalMission();
    SwitchTo(was);
}

/** The banks' menu queues taken: offers and fails (the game's updateUI would pause the shared world for them). */
void Drain()
{
    for (int b = 0; b < kRiders; b++) {
        tMissionMenuQueue* q = QueueOf(b);
        for (int guard = 0; q->Current != q->Next && guard < 16; guard++) {
            const tMissionMenuQueueEntry e = *q->getEntry();
            q->getNextEntry();
            if (e.Cmd == kMissionCmd_MenuStart)
                Offer(b, e.MissionId);
            else if (e.Cmd == kMissionCmd_MenuFail)
                Failed(b, e.MissionId);
        }
    }
    for (int b = 0; b < kRiders; b++)       // round CTMDROP1: a card waits for its player (or the park closes it)
        if (sM.offer[b] >= 0 && PcCtmWorldRiderAuto(b))
            sM.offerTick[b] = Tick();
    for (int b = 0; b < kRiders; b++)
        if (sM.offer[b] >= 0 && Tick() - sM.offerTick[b] >= kOfferTicks) {
            const unsigned int id = (unsigned int)sM.offer[b];
            sM.offer[b] = -1;
            if (First())
                HostLog("ctm", "co-op: rider %d's %s of Big Challenge %u not answered in %d ticks: %s", b,
                        sM.offerKind[b] == kOfferRetry ? "retry card" : "offer", id, kOfferTicks,
                        sM.offerKind[b] == kOfferRetry ? "given up" : "declined");
            if (sM.offerKind[b] == kOfferRetry)
                GiveUp(b, id);
        }
}

/**
 * Round COCHAL: rider @p slot's Restart Challenge or Quit Challenge (@p act; the pause menu's) at this tick, as the
 * offline menu's dialogs do them (the retry card's restart; cWScriptMan::quitLocalMission).
 */
void Menu(int slot, int act)
{
    const unsigned int id = slot >= 0 && slot < kRiders ? LocalOf(slot) : 0xFFFFFFFFu;
    if (id == 0xFFFFFFFFu || sM.offer[slot] >= 0 || !Runs(slot, id)) {
        if (First())
            HostLog("ctm", "co-op: rider %d's %s at tick %d: it runs no Big Challenge (dropped)", slot,
                    act == kActQuit ? "Quit Challenge" : "Restart Challenge", Tick());
        return;
    }
    const int was = sM.cur;
    SwitchTo(slot);
    if (act == kActQuit)
        WM()->quitLocalMission();
    else
        WM()->restartLocalMission();
    SwitchTo(was);
    if (act == kActQuit)
        sM.ended[slot]++;
    else
        sM.retries[slot]++;
    if (First())
        HostLog("ctm", "co-op: rider %d %s Big Challenge %u at tick %d (the pause menu)", slot,
                act == kActQuit ? "quit" : "restarted", id, Tick());
}

/** Rider @p slot's answer @p yes to its offer @p serial, at this tick (every machine: the scheduled command). */
void Apply(int slot, int yes, int serial)
{
    if (slot < 0 || slot >= kRiders || sM.offer[slot] < 0 || sM.serial[slot] != serial) {
        if (First())
            HostLog("ctm", "co-op: rider %d's answer to offer %d at tick %d: no such offer open (dropped)", slot,
                    serial, Tick());
        return;
    }
    const unsigned int id = (unsigned int)sM.offer[slot];
    sM.offer[slot] = -1;
    cWScriptMan* wm = WM();
    if (sM.offerKind[slot] == kOfferRetry) {    // as the failed card's yes / no (cOVState_BIGCHALLENGE_FAIL)
        const int was = sM.cur;
        SwitchTo(slot);
        wm->LocalMissionId = id;
        if (yes)
            wm->restartLocalMission();
        else
            wm->cancelLocalMission();
        SwitchTo(was);
        if (yes)
            sM.retries[slot]++;
        if (First())
            HostLog("ctm", "co-op: rider %d %s Big Challenge %u at tick %d", slot, yes ? "retried" : "gave up", id,
                    Tick());
        return;
    }
    if (yes && Taken(1 - slot, id)) {
        sM.along[slot] = (int)id;
        if (First())
            HostLog("ctm", "co-op: rider %d accepted Big Challenge %u at tick %d, but the partner started it first "
                    "(rider-along)", slot, id, Tick());
        Notify(slot, kNoticeOnIt);
        return;
    }
    const int was = sM.cur;
    SwitchTo(slot);
    wm->LocalMissionId = id;                // as the offer overlay's Yes / No (cOVState_BIGCHALLENGE_START)
    if (yes)
        wm->startLocalMission();
    else
        wm->cancelLocalMission();
    SwitchTo(was);
    if (First())
        HostLog("ctm", "co-op: rider %d %s Big Challenge %u at tick %d", slot, yes ? "started" : "declined", id,
                Tick());
}

/** Keeps answer @p c (once per sequence) for its tick. */
void Keep(const Cmd& c)
{
    for (int i = 0; i < sC.cmds; i++)
        if (sC.cmd[i].seq == c.seq && sC.cmd[i].slot == c.slot && sC.cmd[i].tick == c.tick)
            return;
    if (sC.cmds >= kCmds) {
        memmove(&sC.cmd[0], &sC.cmd[1], (kCmds - 1) * sizeof(Cmd));
        sC.cmds--;
    }
    sC.cmd[sC.cmds++] = c;
}

/** The answers due at this tick (first runs and re-runs alike). */
void ApplyDue()
{
    const int t = Tick();
    for (int i = 0; i < sC.cmds; i++)
        if (sC.cmd[i].tick == t) {
            if (sC.cmd[i].act == kActAnswer)
                Apply(sC.cmd[i].slot, sC.cmd[i].yes, sC.cmd[i].serial);
            else
                Menu(sC.cmd[i].slot, sC.cmd[i].act);
        }
}

/** Sends command or echo @p kind from this frame on (resent kSends times); the oldest gives its place. */
void Queue(int kind, int arg, int seq, int tick)
{
    int at = 0;
    for (int i = 0; i < kSendsOpen; i++) {
        if (!sC.send[i].kind) {
            at = i;
            break;
        }
        if (sC.send[i].sends > sC.send[at].sends)
            at = i;
    }
    const Send s = {kind, arg, seq, tick, 0, kResend};
    sC.send[at] = s;
}

/** A command as its echo's argument: the slot | yes << 1 | the offer's serial << 2 | the action << 9. */
int EchoArg(const Cmd& c)
{
    return c.slot | c.yes << 1 | c.serial << 2 | c.act << 9;
}

/** The server or offline: schedules rider @p slot's command at tick @p at, and tells the clients. */
void Decide(int slot, int yes, int serial, int at, int act)
{
    Cmd c = {at, slot, yes, serial, ++sC.srvSeq & 0xFFFF, act};
    Keep(c);
    if (act == kActAnswer)
        HostLog("ctm", "co-op: rider %d's answer (%s, offer %d) scheduled at tick %d", slot, yes ? "yes" : "no",
                serial, at);
    else
        HostLog("ctm", "co-op: rider %d's %s scheduled at tick %d", slot,
                act == kActQuit ? "Quit Challenge" : "Restart Challenge", at);
    if (PcNetSessionOn() && PcNetIsServer())
        Queue(kPcCtmCmdMissionAt, EchoArg(c), c.seq, at);
}

/** This machine's command of its rider @p slot: offline at the next tick; a client sends it. */
void Ask(int slot, int yes, int serial, int act)
{
    if (!PcNetSessionOn()) {
        Decide(slot, yes, serial, Tick() + 1, act);
        return;
    }
    if (PcNetIsServer())
        return;
    for (int i = 0; i < kSendsOpen; i++)    // (one at a time: the server knows a resend by the newest sequence)
        sC.send[i].kind = 0;
    Queue(kPcCtmCmdMission, yes | serial << 1 | act << 8, ++sC.seq & 0xFFFF, Tick());
}

/** This machine's answer @p yes to its rider @p slot's open offer. */
void Answer(int slot, int yes)
{
    if (slot < 0 || slot >= kRiders || sM.offer[slot] < 0)
        return;
    Ask(slot, yes, sM.serial[slot], kActAnswer);
    if (PcNetSessionOn() && !PcNetIsServer())
        HostLog("ctm", "co-op: this rider's answer (%s, offer %d) at tick %d: sent to the server", yes ? "yes" : "no",
                sM.serial[slot], Tick());
}

// ---- credit ------------------------------------------------------------------------------------------------------

/** cWScriptMission::missionPass for both careers (the owner's bank in the manager). */
void Pass(cWScriptMission* m, int owner)
{
    cWScriptMan* wm = WM();
    const unsigned int id = m->ProcessId;
    void* missions = Iface(10);
    const unsigned int next = cBEMissionInterface_getNextMissionID(missions, (int)id);
    const int peak = cBENewRaceInterface_getLocationPeak1();
    cGame* g = SSXApp ? SSXApp->Game : 0;
    int paid[kRiders] = {-1, -1};
    for (int k = 0; k < kRiders; k++) {
        const int p = k == 0 ? owner : 1 - owner;
        tBEMissionFlags* f = Flags(p, id);
        const int slot = PcCtmCareerSlot(p);
        if (!f || slot < 0 || !g || !g->AI || !g->AI->Riders[slot])
            continue;
        if (p != owner && PcCtmWorldRiderParked(slot))
            continue;                       // round K12: a parked partner earns nothing (its record stays as parked)
        int money = 0;
        if (!f->bIsCompleted) {
            f->bIsCompleted = 1;
            money = cBEEconInterface_getMissionCash(Iface(11), cBEMissionInterface_getDiffLevel(missions, (int)id));
        } else if (p != owner) {
            continue;                       // (the partner had it: nothing again)
        }
        PcHook_career_awards(slot, 1);      // that career's award targets (K9's banks)
        cRider_flagEventMissionSuccess(g->AI->Riders[slot], peak, money);
        PcHook_career_awards(slot, 0);
        paid[p] = money;
        sM.credits[p]++;
        if (next != 0xFFFFFFFFu)
            f->bIsShowIcon = 0;
    }
    if (next != 0xFFFFFFFFu) {
        if (m->MissionScriptCode[1])
            cWScriptMan_runScriptCode(wm, m, m->MissionScriptCode[1]);
        for (int p = 0; p < kRiders; p++) {
            tBEMissionFlags* n = PcCtmWorldRiderParked(PcCtmCareerSlot(p)) ? 0 : Flags(p, next);
            if (n && n->bIsLocked) {
                n->bIsLocked = 0;
                n->bIsReady = 1;
                n->bIsShowIcon = 1;
            }
        }
    } else if (m->MissionScriptCode[1]) {
        cWScriptMan_runScriptCode(wm, m, m->MissionScriptCode[1]);
    }
    cWScriptMan_updateWorld(wm);
    m->missionUpdateWorld();                // round COCHAL: updateWorld leaves out the manager's own challenge, still
                                            // this one: its objects stayed until another challenge's end
    wm->processPass(m);
    cReplay_reset(SSXApp->Game->Replay);
    cReplay_startRace(SSXApp->Game->Replay);
    sM.passes[owner]++;
    if (First())
        HostLog("ctm", "co-op: rider %d passed Big Challenge %u at tick %d: the host's career %s, the partner's %s%s",
                owner, id, Tick(), paid[0] < 0 ? "had it" : "credited", paid[1] < 0 ? "had it" : "credited",
                next != 0xFFFFFFFFu ? " (its next unlocked where locked)" : "");
    if (paid[1 - owner] >= 0)
        Notify(1 - owner, kNoticeComplete);
}

/** cWScriptMission::missionFail in its owner's record. */
void Fail(cWScriptMission* m, int owner)
{
    tBEMissionFlags* f = Flags(owner, m->ProcessId);
    if (f && !f->bIsAvailable)
        f->bIsAvailable = 1;
    if (m->MissionScriptCode[2])
        cWScriptMan_runScriptCode(WM(), m, m->MissionScriptCode[2]);
    else
        m->missionUpdateWorld();
    if (m->State == kTaskState_Update)
        m->end();
}

// ---- the log (probe P3b) -------------------------------------------------------------------------------------------

const char* CmdName(int cmd)
{
    static const char* const kNames[] = {"Stop", "Start", "EndTask", "Restart", "Complete", "Fail", "6", "7",
                                         "MenuStart", "MenuFail", "10", "11", "IsReady", "IsLocked", "IsAvailable",
                                         "IsCompleted", "IsShowIcon", "UpdateWorld", "End", "IsLast"};
    return cmd >= 0 && cmd < 20 ? kNames[cmd] : "?";
}

/** The log's script context: the process, the collided instance or the world-update script that runs. */
void Context(char* out, int size)
{
    cWScriptMan* wm = WM();
    if (wm->CurrentProcess)
        snprintf(out, size, "%s %u task %d", wm->CurrentProcess->isMission() ? "mission" : "process",
                 wm->CurrentProcess->ProcessId, wm->CurrentProcess->RunningTask);
    else if (wm->Inst)
        snprintf(out, size, "instance %#x's script", wm->Inst->m_RID);
    else if (sC.worldCtx != 0xFFFFFFFFu)
        snprintf(out, size, "mission %u's world update", sC.worldCtx);
    else
        snprintf(out, size, "no script");
}

void LogActive()
{
    for (int b = 0; b < (sM.ready ? kRiders : 1); b++) {
        unsigned int ids[8];
        int n = 0;
        for (cWScriptProcess* p = sM.ready ? ActiveOf(b) : WM()->ActiveList.List; p && n < 8; p = p->Next)
            ids[n++] = p->ProcessId;
        if (n == sC.activeLoggedN[b] && !memcmp(ids, sC.activeLogged[b], n * sizeof ids[0]))
            continue;
        char t[160];
        int at = 0;
        for (int i = 0; i < n; i++)
            at += snprintf(t + at, sizeof t - at, " %u", ids[i]);
        HostLog("ctm", "mission log: tick %d: bank %d's running processes:%s", Tick(), b, n ? t : " none");
        memcpy(sC.activeLogged[b], ids, sizeof ids);
        sC.activeLoggedN[b] = n;
        sC.seen = 0;                        // (a new run: its HUD calls logged once again)
    }
}

/** Rider @p r runs no Big Challenge and starts none (the game's IsShowIcon test: S24, for its own bank). */
bool Free(int r)
{
    cWScriptMan* wm = WM();
    if (r == sM.cur)
        return wm->LocalMissionCmd != kLocalMissionCmd_Start && !wm->isLocalMissionActive();
    if (sM.bank[r].localCmd == kLocalMissionCmd_Start)
        return false;
    for (cWScriptProcess* p = sM.bank[r].active; p; p = p->Next)
        if (p->isMission() && ((cWScriptMission*)p)->Scope == kMissionScope_Local)
            return false;
    return true;
}

/** The answer to question @p cmd about challenge @p id from career @p p's record (the game's, profile 0, when -1). */
int Question(int cmd, unsigned int id, int p)
{
    cWScriptMan* wm = WM();
    if (id == 0xFFFFFFFFu) {
        cWScriptMission* m = (cWScriptMission*)wm->getCurrentMission();
        id = m ? m->ProcessId : 0xFFFFFFFFu;
        if (id == 0xFFFFFFFFu)
            return 0;
    }
    if (cmd == kMissionCmd_IsLast)
        return cBEMissionInterface_getNextMissionID(Iface(10), (int)id) == 0xFFFFFFFFu;
    const tBEMissionFlags* f = Flags(p < 0 ? 0 : p, id);
    if (!f)
        return 0;
    switch (cmd) {
    case kMissionCmd_IsReady:
        return f->bIsReady;
    case kMissionCmd_IsLocked:
        return f->bIsLocked;
    case kMissionCmd_IsAvailable:
        return f->bIsAvailable;
    case kMissionCmd_IsCompleted:
        return f->bIsCompleted;
    case kMissionCmd_IsShowIcon:
        if (On() && sM.ready ? !Free(p < 0 ? 0 : p)
                             : wm->LocalMissionCmd == kLocalMissionCmd_Start || wm->isLocalMissionActive())
            return 0;
        return f->bIsShowIcon;
    }
    return 0;
}

/**
 * A question from the shared world (a world-update script, an instance's focus script): the world shows a challenge's
 * icon when either rider is free and its career shows it (the first such rider: its record answers the script's
 * next questions); each screen then hides what its own rider's career does not show (PcCtmMissionIconHidden).
 */
int WorldQuestion(int cmd, unsigned int id)
{
    if (cmd == kMissionCmd_IsShowIcon) {
        sC.iconRider = -1;
        for (int r = 0; r < kRiders && sC.iconRider < 0; r++)
            if (Question(cmd, id, r))
                sC.iconRider = r;
        return sC.iconRider >= 0;
    }
    return Question(cmd, id, sC.iconRider >= 0 ? sC.iconRider : 0);
}

/** The icon table's place of instance @p rid (its own, or the free one it would take); -1: the table is full. */
int IconAt(unsigned int rid)
{
    unsigned int h = rid * 2654435761u >> 22;               // (kIcons = 1 << 10)
    for (int n = 0; n < kIcons; n++, h = (h + 1) % kIcons)
        if (!sC.iconRid[h] || sC.iconRid[h] == rid)
            return (int)h;
    return -1;
}

/**
 * Notes instance @p rid as challenge @p id's icon: what its world-update script makes (MakeObject). Round COCHAL: what
 * that script hides is not its icon alone but every object the challenge uses (its gates, targets, pickups:
 * HideInstance, up to 156), and its task's MakeObject makes those: taken for icons, they were hidden on the screen of
 * the rider who ran the challenge and drawn on the partner's.
 */
void NoteIcon(unsigned int rid, unsigned int id)
{
    const int i = rid ? IconAt(rid) : -1;
    if (i < 0)
        return;
    if (!sC.iconRid[i])
        sC.iconHidden[i] = -1;
    sC.iconRid[i] = rid;
    sC.iconId[i] = id;
}

/** Rider @p view's screen hides instance @p rid: another icon than its own career's (or any, while it runs one). */
bool IconHidden(unsigned int rid, int view)
{
    const int i = IconAt(rid);
    return i >= 0 && sC.iconRid[i] == rid && !Question(kMissionCmd_IsShowIcon, sC.iconId[i], view);
}

/**
 * The log (round COCHAL): each rider's challenge's objects as this machine has them: how many, how many of them are in
 * the world now (not hidden), how many this screen hides. A line when one of the numbers changes, its end too.
 */
void LogObjects()
{
    static int sWas[kRiders][4];
    for (int b = 0; b < kRiders; b++) {
        const int run = Runs(b, sM.objId[b]);
        int in = 0, hid = 0, stood = 0;
        for (int i = 0; i < sM.objs[b]; i++) {
            in += InWorld(sM.obj[b][i]);
            stood += sC.stood[b][i];
            hid += IconHidden(sM.obj[b][i], PcNetViewRider());
        }
        const int now[4] = {(int)sM.objId[b] + run, sM.objs[b], in, hid};
        if (!sM.objs[b] || !memcmp(now, sWas[b], sizeof now))
            continue;
        memcpy(sWas[b], now, sizeof now);
        HostLog("ctm", "mission log: tick %d: rider %d's Big Challenge %u %s: %d objects%s, %d in the world, %d hidden "
                "on rider %d's screen, %d stood before", Tick(), b, sM.objId[b], run ? "runs" : "is over", sM.objs[b],
                sM.gates[b] ? " (gates)" : "", in, hid, PcNetViewRider(), stood);
    }
}

bool IsQuestion(int cmd)
{
    return (cmd >= kMissionCmd_IsReady && cmd <= kMissionCmd_IsShowIcon) || cmd == kMissionCmd_IsLast;
}

} // namespace

extern "C" void PcCtmMissionBegin(int on)
{
    memset(&sM, 0, sizeof sM);
    const int log = sC.log;
    memset(&sC, 0, sizeof sC);
    sC.worldCtx = 0xFFFFFFFFu;
    for (int b = 0; b < kRiders; b++) {
        sM.offer[b] = -1;
        sM.along[b] = -1;
        sC.lastSeq[b] = -1;
        sC.passTest[b] = -1;
        sC.answeredSerial[b] = -1;
    }
    sC.hudWas = sC.eventWas = sC.soundOwner = -1;
    sC.hudLogged = 0xFFFFFFFFu;
    const char* lg = getenv("SSX3_CTM_MISSION_LOG");
    sC.log = (lg && atoi(lg) > 0) || log;
    if (!on)
        return;
    sM.on = 1;
    sC.on = 1;
    sC.answerTest = getenv("SSX3_CTM_COOP_ANSWER");
    const char* d = getenv("SSX3_CTM_COOP_ANSWER_DELAY");
    sC.answerDelay = d && atoi(d) > 0 ? atoi(d) : 30;
    const char* ld = getenv("SSX3_CTM_COOP_LEAD");
    sC.lead = ld && *ld ? atoi(ld) : kLeadTicks;
    for (const char* o = getenv("SSX3_CTM_COOP_OFFER"); o && *o && sC.offerTests < 8;) {
        int* t = sC.offerTest[sC.offerTests];
        unsigned int id = 0;
        if (sscanf(o, "%d:%d:%u", &t[0], &t[1], &id) == 3 && t[0] >= 0 && t[0] < kRiders) {
            t[2] = (int)id;
            sC.offerTests++;
        }
        o = strchr(o, ',');
        o = o ? o + 1 : 0;
    }
    for (const char* o = getenv("SSX3_CTM_COOP_LEAVE"); o && *o && sC.leaveTests < 8;) {
        int* t = sC.leaveTest[sC.leaveTests];
        if (sscanf(o, "%d:%d:%d", &t[0], &t[1], &t[2]) == 3 && t[0] >= 0 && t[0] < kRiders)
            sC.leaveTests++;
        o = strchr(o, ',');
        o = o ? o + 1 : 0;
    }
    const char* pt = getenv("SSX3_CTM_COOP_PASS_TEST");
    if (pt && *pt) {
        sC.passTest[0] = atoi(pt);
        const char* c = strchr(pt, ',');
        sC.passTest[1] = c ? atoi(c + 1) : -1;
    }
    HostLog("ctm", "co-op Big Challenges: both riders at once (a bank of the mission state each), credited to both; "
            "offers do not pause the world");
}

extern "C" void PcCtmMissionRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(unsigned long)&sM;
    *hi = sM.on && PcCtmCoop() ? *lo + (unsigned int)sizeof sM : *lo;
}

extern "C" unsigned int PcCtmMissionHash(unsigned int h)
{
    if (!On())
        return h;
    const unsigned int* w = (const unsigned int*)&sM;
    for (unsigned int i = 0; i < offsetof(MSim, bank) / 4; i++)
        h = (h ^ w[i]) * 16777619u;
    if (!sM.ready)
        return h;
    Store(sM.cur);                          // (the held bank's copy current: the hash reads the copies)
    for (int b = 0; b < kRiders; b++) {
        const Bank& k = sM.bank[b];
        const unsigned int* s = (const unsigned int*)&k.state;
        for (unsigned int i = 0; i < sizeof k.state / 4; i++)
            h = (h ^ s[i]) * 16777619u;
        h = (h ^ k.localId) * 16777619u;
        h = (h ^ (unsigned int)k.localCmd) * 16777619u;
        h = (h ^ k.localCmdId) * 16777619u;
        for (const cWScriptProcess* p = k.active; p; p = p->Next)
            h = (h ^ p->ProcessId ^ (unsigned int)p->State << 28) * 16777619u;
    }
    return h;
}

extern "C" void PcCtmMissionRider(struct cRider* rider)
{
    if (!On() || !sM.ready || sC.inUpdate)
        return;
    const int idx = rider ? rider->mAIIndex : 0;
    SwitchTo(idx >= 0 && idx < kRiders ? idx : 0);
    sC.worldCtx = 0xFFFFFFFFu;
}

extern "C" unsigned int PcCtmWorldMissionOf(int rider, int nth);        // pc/ctm/world.cpp (round K15)

extern "C" void PcCtmMissionTickEnd(struct cGame* game)
{
    (void)game;
    if (sC.log && WM() && PcCtmWorldOn() && First())
        LogActive();
    if (!On() || !sM.ready)
        return;
    SwitchTo(0);
    if (sC.log && First() && Tick() % 30 == 0)
        LogObjects();
    for (int b = 0; b < kRiders; b++)       // a test: rider b's running challenge passed at this tick (the game's own
        if (sC.passTest[b] >= 0 && Tick() == sC.passTest[b] && LocalOf(b) != 0xFFFFFFFFu) {  // Complete command)
            SwitchTo(b);
            if (First())
                HostLog("ctm", "SSX3_CTM_COOP_PASS_TEST: rider %d's Big Challenge %u completed at tick %d (a test)", b,
                        WM()->LocalMissionId, Tick());
            WM()->doMissionCmd(WM()->LocalMissionId, kMissionCmd_Complete, b);
            SwitchTo(0);
        }
    for (int i = 0; i < sC.offerTests; i++)    // a test: a trigger's offer to a rider (its bank's menu entry)
        if (sC.offerTest[i][1] == Tick()) {
            const int b = sC.offerTest[i][0];
            if (sC.offerTest[i][2] < 1000) {    // (round K15: the N-th open to the rider at its location)
                int nth = sC.offerTest[i][2];
                unsigned int id = 0;
                for (int k = 1; nth > 0 && (id = PcCtmWorldMissionOf(b, k)) != 0; k++)
                    nth -= Question(kMissionCmd_IsShowIcon, id, b) != 0;
                sC.offerTest[i][2] = (int)id;
            }
            SwitchTo(b);
            if (First())
                HostLog("ctm", "SSX3_CTM_COOP_OFFER: Big Challenge %u offered to rider %d at tick %d (a test)",
                        (unsigned int)sC.offerTest[i][2], b, Tick());
            WM()->doMissionCmd((unsigned int)sC.offerTest[i][2], kMissionCmd_MenuStart, b);
            SwitchTo(0);
        }
    Drain();
    sC.worldCtx = 0xFFFFFFFFu;
    for (int i = 0; i < sC.leaveTests; i++)    // a test: a rider's location start (applied at the next tick's end)
        if (sC.leaveTest[i][1] == Tick()) {
            if (First())
                HostLog("ctm", "SSX3_CTM_COOP_LEAVE: rider %d enters location %d at tick %d (a test)", sC.leaveTest[i][0],
                        sC.leaveTest[i][2], Tick());
            PcCtmWorldActivate(sC.leaveTest[i][0], sC.leaveTest[i][2]);
        }
    // mission riders: the preview's playback rider only (cPlaybackMan::startPreview / stopPreview); previews are refused
    // in a career segment (S21), and cAI::update with one loaded runs Players[0] and it only (rider 1 would stop)
    const cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (ai && ai->NumberOfMissionRidersLoaded > 0 && !sC.missionRiders && First()) {
        sC.missionRiders = ai->NumberOfMissionRidersLoaded;
        HostLog("ctm", "co-op: %d mission rider(s) loaded at tick %d (a preview's playback; never expected in a co-op "
                "world: cAI::update would run rider 0 and the mission rider only)", sC.missionRiders, Tick());
    }
}

extern "C" int PcCtmMissionSkip(unsigned int id)
{
    if (!On() || !sM.ready || id == 0xFFFFFFFFu)
        return 0;
    return LocalOf(0) == id || LocalOf(1) == id;
}

extern "C" int PcCtmMissionCallC(int func, int numArgs, void* args, void* ret)
{
    const luno_cLunoCArg* p = (const luno_cLunoCArg*)args;
    if ((func <= kMakeAnimObject || func == kShowInstance || func == kHideInstance || func == kCheckGate) && On()
        && sM.ready) {
        cWScriptMan* w = WM();
        unsigned int rid = w->Inst ? w->Inst->m_RID : 0;    // (no instance named: the script's current one)
        for (int i = 0; i < numArgs; i++)
            if (p[i].Index == 0)
                rid = (unsigned int)p[i].Arg.Data.Int;
        const bool world = sC.worldCtx != 0xFFFFFFFFu;
        const bool task = !world && w->CurrentProcess && w->CurrentProcess->isMission();
        const unsigned int id = world ? sC.worldCtx : task ? w->CurrentProcess->ProcessId : 0xFFFFFFFFu;
        if (func == kHideInstance) {
            // round COCHAL: a chain's challenges share their objects, and every world update has each one that does not
            // run hide its own: not those another rider's challenge uses now
            for (int b = 0; id != 0xFFFFFFFFu && b < kRiders; b++)
                if (sM.objId[b] != id && Uses(b, rid)) {
                    if (sC.log && First())
                        HostLog("ctm", "mission log: tick %d: Big Challenge %u hides instance %#x: kept, rider %d's %u "
                                "uses it", Tick(), id, rid, b, sM.objId[b]);
                    luno_cLunoVar* r = (luno_cLunoVar*)ret;
                    r->Type = eLunoVar_Nil;
                    r->Data.Int = 0;
                    return 1;
                }
        } else if (world) {
            if (func == kMakeObject)
                NoteIcon(rid, id);
        } else if (task && id == LocalOf(sM.cur) && (rid || func == kCheckGate)) {
            NoteObject(id, rid, func == kCheckGate);
        }
    }
    if (!sC.log || !WM() || !PcCtmWorldOn() || !First())
        return 0;
    // the calls that touch instances or the mission's state (probe P3b), each (process, function) pair's HUD calls once
    static const unsigned char kTouch[] = {0, 2, 3, 16, 27, 28, 29, 32, 34, 35, 40, 45, 46, 47, 51, 56, 57, 58, 64,
                                           75, 76, 81, 82, 83, 98, 107};
    bool touch = false;
    for (unsigned int i = 0; i < sizeof kTouch; i++)
        touch |= kTouch[i] == func;
    if (!touch || func == 40)               // (40, MissionFunc: doMissionCmd's own log has its answer)
        return 0;
    cWScriptMan* wm = WM();
    const bool hud = func == 75 || func == 76 || func == 81 || func == 83 || func == 98;
    if (hud) {
        const unsigned int proc = wm->CurrentProcess ? wm->CurrentProcess->ProcessId : 0;
        for (int i = 0; i < sC.seen; i++)
            if (sC.seenProc[i] == proc && sC.seenFunc[i] == func)
                return 0;
        if (sC.seen < kSeen) {
            sC.seenProc[sC.seen] = proc;
            sC.seenFunc[sC.seen++] = func;
        }
    }
    char ctx[64], a[128];
    Context(ctx, sizeof ctx);
    int at = 0;
    for (int i = 0; i < numArgs && at < (int)sizeof a - 16; i++)
        at += snprintf(a + at, sizeof a - at, " %d=%#x", p[i].Index, (unsigned int)p[i].Arg.Data.Int);
    HostLog("ctm", "mission log: tick %d: %s (rider %d, bank %d): C function %d%s", Tick(), ctx, wm->Being, sM.cur,
            func, at ? a : "");
    return 0;
}

extern "C" int PcHook_career_mission_cmd(int id, int cmd, int* ctx, int* answer, int* force)
{
    cWScriptMan* wm = WM();
    if (!wm)
        return 0;
    const bool on = On() && sM.ready;
    if (on && *ctx == 0 && sM.cur == 1)
        *ctx = 1;                           // (processLocalMissionCmd's "the local rider": the bank's own)
    const int rider = *ctx != -1 ? *ctx : wm->Being;
    // the asking rider: a mission's own task (its bank's rider), a collide script (the collider), a command's context;
    // the shared world (a world-update script, an instance's focus script) asks for both
    const bool world = on && *ctx == -1 && (sC.worldCtx != 0xFFFFFFFFu || (!wm->CurrentProcess && !wm->CollideInfo));
    const int r = rider >= 0 && rider < kRiders ? rider : 0;
    const int a = !IsQuestion(cmd) ? 0 : world ? WorldQuestion(cmd, (unsigned int)id)
                                               : Question(cmd, (unsigned int)id, on ? r : 0);
    if (sC.log && PcCtmWorldOn() && First()) {
        char c[64];
        Context(c, sizeof c);
        if (IsQuestion(cmd))
            HostLog("ctm", "mission log: tick %d: %s (rider %d, bank %d): %s(%d) = %d (%s)", Tick(), c, rider, sM.cur,
                    CmdName(cmd), id, a, world ? "the world: either rider" : on && r ? "rider 1's record"
                                                                                  : "rider 0's record");
        else
            HostLog("ctm", "mission log: tick %d: %s (rider %d, bank %d): %s(%d)", Tick(), c, rider, sM.cur,
                    CmdName(cmd), id);
    }
    if (!on)
        return 0;
    *force = 1;                             // S23: both one-player gates open in a co-op world
    if (!IsQuestion(cmd))
        return 0;
    *answer = a;
    return 1;
}

extern "C" int PcHook_career_missions_setup(struct cWScriptMan* wm)
{
    if (!On())
        return 0;
    // Round K10b: a setup again (rider 0's location start: PcCtmMissionLocationLeft(0) ended its challenge before the
    // purge) keeps rider 1's bank whole: its state, its local mission, its running processes, its offer.
    const bool again = sM.ready;
    if (again && sM.cur != 0) {             // (never expected: setups run at rest, rider 0's bank held)
        const int c = sM.cur;
        HostLog("ctm", "co-op: the missions set up again with rider %d's bank held: its processes went with the purge",
                c);
        Store(c);
        sM.bank[c].active = 0;
        sM.bank[c].localId = 0xFFFFFFFFu;
        sM.bank[c].localCmd = 0;
        Load(0);
        cProcessList_deleteAll(&wm->ActiveList);    // (rider 0's, stored: not the purge's)
        sM.cur = 0;
    }
    if (again && wm->LocalMissionId != 0xFFFFFFFFu && First())
        HostLog("ctm", "co-op: rider 0's Big Challenge %u ended by the missions' setup (rider 0's location)",
                wm->LocalMissionId);
    sM.ready = 0;
    wm->LocalMissionId = 0xFFFFFFFFu;       // (purgeMissions deleted the manager's processes: rider 0 runs none)
    wm->LocalMissionCmd = 0;
    Store(0);                               // the purged manager: rider 0's bank (both banks' at the first setup)
    if (!again) {
        sM.bank[1] = sM.bank[0];
        sM.bank[1].active = 0;
        cWScriptManState* s1 = &sM.bank[1].state;
        s1->Being = 1;
        s1->Events.NumEvents = 0;
        s1->MissionMenuQueue.Current = s1->MissionMenuQueue.Next = 0;
    }
    sM.bank[0].state.Being = 0;
    Load(0);
    sM.cur = 0;
    sM.ready = 1;
    sM.offer[0] = -1;
    if (!again)
        sM.offer[1] = -1;
    // cWScriptMan::setupMissions with its one-player gate open for the co-op world's two humans (S23)
    cPlaybackMan_purgeLocation(SSXApp->Game->PlaybackMan);
    int n = 0, kept = 0;
    const int sections = (int)wm->World->m_pWorldCache->m_WorldView.getNumSections();
    for (int i = 0; i < sections; i++) {
        const int cnt = wm->World->getNumMissionScripts(i);
        tWScriptMissionData* defs = (tWScriptMissionData*)(unsigned long)wm->World->getMissionScripts(i);
        for (int j = 0; j < cnt; j++, n++) {
            if (again && Runs(1, defs[j].ProcessId)) {
                kept++;                     // (rider 1 runs it: its process stays in its bank, no second one)
                continue;
            }
            cWScriptMan_addProcess1(wm, i, &defs[j], (i << 16) + i, false);
        }
    }
    const cBENewRaceInterface* newRace = (cBENewRaceInterface*)Iface(kInt_Newrace);
    SSXApp->Game->PlaybackMan->initLocation(newRace->getLocation()->fileName);
    cWScriptMan_updateWorld(wm);
    HostLog("ctm", "co-op: %d Big Challenges set up at location %d for both riders (a bank each)%s", n,
            PcCtmWorldRiderLocation(0), kept ? "; rider 1's running one kept in its bank" : "");
    return 1;
}

extern "C" int PcHook_career_mission_skip(int id)
{
    sC.worldCtx = (unsigned int)id;         // (-1: the world-update scripts are over)
    return PcCtmMissionSkip((unsigned int)id);
}

extern "C" int PcCtmMissionIconHidden(struct cMoveNode* node)
{
    if (!sC.on || !On() || !sM.ready || !node || !node->Instance)
        return 0;
    const int view = PcNetViewRider();
    if (view < 0 || view >= kRiders)
        return 0;
    const unsigned int rid = node->Instance->m_RID;
    const int i = IconAt(rid);
    if (i < 0 || sC.iconRid[i] != rid)
        return 0;
    const int hidden = !Question(kMissionCmd_IsShowIcon, sC.iconId[i], view);
    if (sC.log && hidden != sC.iconHidden[i])
        HostLog("ctm", "mission log: tick %d: Big Challenge %u's icon (instance %#x) %s on rider %d's screen", Tick(),
                sC.iconId[i], rid, hidden ? "hidden" : "drawn", view);
    sC.iconHidden[i] = (signed char)hidden;
    return hidden;
}

/**
 * Round COCHAL (hook jam_object_hits: cRider::objectIntersect, the rider's static-object hits): an object of the
 * partner's running challenge that this rider's own does not use leaves its hits: a gate, a target or a pickup counts
 * for its runner only, and the partner rides through it.
 */
extern "C" void PcCtmMissionHits(struct cRider* rider, struct tIntersectInfo* hits, int* n)
{
    const int b = rider ? rider->mAIIndex : -1;
    if (!hits || !n || *n <= 0 || b < 0 || b >= kRiders || !On() || !sM.ready || !sM.objs[1 - b]
        || !Runs(1 - b, sM.objId[1 - b]))
        return;
    int keep = 0;
    for (int i = 0; i < *n; i++) {
        const tInstanceRecord* inst = hits[i].Inst;
        if (inst && Uses(1 - b, inst->m_RID) && !Uses(b, inst->m_RID)) {
            if (sC.log && First())
                HostLog("ctm", "mission log: tick %d: rider %d touches %#x of rider %d's Big Challenge %u: passed "
                        "through", Tick(), b, inst->m_RID, 1 - b, sM.objId[1 - b]);
            continue;
        }
        if (keep != i)
            hits[keep] = hits[i];
        keep++;
    }
    *n = keep;
}

extern "C" int PcHook_career_missions_update(struct cWScriptMan* wm)
{
    if (!On() || !sM.ready || sC.inUpdate)
        return 0;
    sC.inUpdate = 1;
    SwitchTo(0);
    ApplyDue();
    for (int b = 0; b < kRiders; b++) {
        SwitchTo(b);
        sC.worldCtx = 0xFFFFFFFFu;
        wm->update();                       // (the game's own, this bank's: the hook lets its own call through)
    }
    SwitchTo(0);
    sC.inUpdate = 0;
    return 1;
}

extern "C" int PcHook_career_mission_end(struct cWScriptMission* m, int pass)
{
    if (!On() || !sM.ready || !m)
        return 0;
    if (pass)
        Pass(m, sM.cur);
    else
        Fail(m, sM.cur);
    return 1;
}

/** This player's challenge card is the one on the screen (a quarter second for dropped pictures): it has the pad. */
static bool CardShown()
{
    return sC.shownNs && HostMonotonicNs() - sC.shownNs < 250000000ull;
}

extern "C" void PcCtmMissionFrame(struct cGame* game)
{
    if (!sC.on || !On())
        return;
    const bool server = PcNetSessionOn() && PcNetIsServer();
    if (server && game)
        return;                             // (the server's: PcCtmServerFrame's call, every frame of its loop)
    const int view = PcNetViewRider();
    // the test's answers (as the card's would be), on the answering rider's machine (offline: both riders)
    if (sC.answerTest && !server)
        for (int b = 0; b < kRiders; b++) {
            if (sM.offer[b] < 0 || (PcNetSessionOn() && b != view) || Tick() - sM.offerTick[b] < sC.answerDelay
                || sC.answeredSerial[b] == sM.serial[b])
                continue;
            const char* p = sC.answerTest;
            int yes = 1;
            for (int i = 0; p && *p; i++) {
                yes = !strncmp(p, "yes", 3);
                if (i == sC.answered[b])
                    break;
                const char* c = strchr(p, ',');
                if (!c)
                    break;
                p = c + 1;
            }
            sC.answered[b]++;
            HostLog("ctm", "SSX3_CTM_COOP_ANSWER: rider %d answers %s to offer %d (a test)", b, yes ? "yes" : "no",
                    sM.serial[b]);
            sC.answeredSerial[b] = sM.serial[b];
            Answer(b, yes);
        }
    // the card's own answer (an online client: the machine's pad, which the card has: its rider rides on neutral)
    if (PcNetSessionOn() && !server && view >= 0 && view < kRiders && SSXApp) {
        void* in = SSXApp->Inputs[0];
        const int next = in && cInput_getState(in, kUiNext), prev = in && cInput_getState(in, kUiPrevious);
        // round COCHAL: the pause menu over the card has the pad (its Cross answered the card too), and so has the
        // Start that opens it (the UI's Next is Cross or Start: it began the challenge), and the partner's Transport
        // or gate, whose card is drawn before this one
        const int menu = !CardShown() || (SSXApp->Game && SSXApp->Game->UI && cOVStateManager_pauseOverlayActive())
            || (in && (cInput_getState(in, kUiStart) || cInput_getState(in, kMenuButton)));
        if (!menu && sM.offer[view] >= 0 && sC.answeredSerial[view] != sM.serial[view] && !sC.keyHeld
            && (next || prev)) {
            sC.answeredSerial[view] = sM.serial[view];
            Answer(view, next ? 1 : 0);
            PcUiSoundOnce(next ? kPcUiAccept : kPcUiDecline, 0x60000000 | sM.offerTick[view], "BIG CHALLENGE, own answer");
        }
        sC.keyHeld = menu || next || prev;
    }
    for (int i = 0; i < kSendsOpen; i++) {
        Send& o = sC.send[i];
        if (!o.kind || ++o.frames < kResend)
            continue;
        o.frames = 0;
        for (int s = 0; s < (server ? kRiders : 1); s++)
            PcNetCareerSend(s, o.kind, o.arg, o.seq, o.tick);
        if (++o.sends >= kSends)
            o.kind = 0;
    }
}

extern "C" int PcCtmMissionServerCommand(int slot, int kind, int arg, int seq, int tick)
{
    (void)tick;
    if (kind != kPcCtmCmdMission)
        return 0;
    if (!On() || slot < 0 || slot >= kRiders || seq == sC.lastSeq[slot])
        return 1;                           // (a resend: decided once)
    sC.lastSeq[slot] = seq;
    const int serial = arg >> 1 & 0x7F, act = arg >> 8 & 3;
    if (act != kActAnswer) {                // round COCHAL: the pause menu's (dropped there if it runs none then)
        Decide(slot, 0, 0, Tick() + sC.lead, act);
        return 1;
    }
    if (sM.offer[slot] < 0 || sM.serial[slot] != serial) {
        HostLog("ctm", "co-op: slot %d's answer to offer %d (seq %d) with no such offer open at tick %d: dropped", slot,
                serial, seq, Tick());
        return 1;
    }
    Decide(slot, arg & 1, serial, Tick() + sC.lead, kActAnswer);
    return 1;
}

extern "C" int PcCtmMissionSchedList(int tick, int (*out)[4], int max)
{
    int n = 0;
    for (int i = 0; On() && i < sC.cmds && n < max; i++) {
        const Cmd& c = sC.cmd[i];
        if (c.tick <= tick)
            continue;
        out[n][0] = kPcCtmCmdMissionAt;
        out[n][1] = EchoArg(c);
        out[n][2] = c.seq;
        out[n++][3] = c.tick;
    }
    return n;
}

extern "C" int PcCtmMissionClientEcho(int kind, int arg, int seq, int tick)
{
    if (kind != kPcCtmCmdMissionAt)
        return 0;
    if (!On())
        return 1;
    for (int i = 0; i < sC.cmds; i++)       // (a resend; two riders' echoes can be on the way at once)
        if (sC.cmd[i].seq == seq && sC.cmd[i].tick == tick)
            return 1;
    Cmd c = {tick, arg & 1, arg >> 1 & 1, arg >> 2 & 0x7F, seq, arg >> 9 & 3};
    Keep(c);
    for (int i = 0; c.slot == PcNetViewRider() && i < kSendsOpen; i++)
        if (sC.send[i].kind == kPcCtmCmdMission && (sC.send[i].arg >> 8 & 3) == c.act)
            sC.send[i].kind = 0;            // (answered)
    const int now = Tick();
    HostLog("ctm", "co-op: the server scheduled rider %d's %s (%s, offer %d) at tick %d (here tick %d)%s", c.slot,
            c.act == kActAnswer ? "answer" : c.act == kActQuit ? "Quit Challenge" : "Restart Challenge",
            c.yes ? "yes" : "no", c.serial, tick, now, now >= tick ? ": rolled back to it" : "");
    if (now >= tick) {
        const int ai = PcRaceAiTick(tick - 1);
        if (ai >= 0)
            PcRollbackRequest(ai);
    }
    return 1;
}

extern "C" void PcHook_career_hud_bank(int on)
{
    if (!sC.on || !On() || !sM.ready)
        return;
    if (!on) {
        if (sC.hudWas >= 0)
            SwitchTo(sC.hudWas);
        sC.hudWas = -1;
        return;
    }
    const int view = PcNetViewRider();
    if (sC.hudWas >= 0 || sC.inUpdate || view < 0 || view >= kRiders || view == sM.cur)
        return;
    sC.hudWas = sM.cur;                     // (the swap is exact: Store and Load copy the bank both ways)
    SwitchTo(view);
    if (sC.log && WM()->LocalMissionId != sC.hudLogged) {
        sC.hudLogged = WM()->LocalMissionId;
        HostLog("ctm", "mission log: tick %d: the HUD shows rider %d's bank (Big Challenge %d)", Tick(), view,
                (int)sC.hudLogged);
    }
}

extern "C" void PcCtmMissionHudBank(struct cUIState* state, int on)
{
    static int hud;
    if (!sC.on || !On() || !state)
        return;
    if (!hud)
        hud = GetHashValue32("hud");
    if (state->mHashName == hud)
        PcHook_career_hud_bank(on);
}

extern "C" int PcHook_career_mission_sound(int kind)
{
    if (!sC.on || !On() || !sM.ready)
        return 0;
    const int owner = sC.soundOwner >= 0 ? sC.soundOwner : sM.cur;
    const int view = PcNetViewRider();
    const int skip = view >= 0 && view < kRiders && owner != view;     // (per machine: every run of a tick alike)
    if (sC.log && First())
        HostLog("ctm", "mission log: tick %d: rider %d's Big Challenge %s sound: %s here (this machine shows rider %d)",
                Tick(), owner, kind == kSoundBegin ? "start" : kind == kSoundComplete ? "complete" : "end",
                skip ? "silent" : "played", view);
    return skip;
}

extern "C" void PcHook_career_mission_section(int section)
{
    if (!On() || !sM.ready)
        return;
    for (int b = 0; b < kRiders; b++) {
        const bool held = b == sM.cur;
        const unsigned int id = LocalOf(b);
        bool local = false;
        int n = 0;
        if (held) {                         // the game's own unload takes the held bank's: its local one noted only
            for (const cWScriptProcess* p = WM()->ActiveList.List; p; p = p->Next)
                local |= p->SectionId == (unsigned int)section && p->ProcessId == id;
        } else {
            for (cWScriptProcess** pp = &sM.bank[b].active; *pp;) {   // (unlinked, then deleted as the game's)
                cWScriptProcess* p = *pp;
                if (p->SectionId != (unsigned int)section) {
                    pp = &p->Next;
                    continue;
                }
                *pp = p->Next;
                local |= p->ProcessId == id;
                delete p;
                n++;
            }
        }
        if (!local && !n)
            continue;
        if (local) {                        // its challenge's process went: the challenge ends there (no reset)
            if (held)
                WM()->LocalMissionId = 0xFFFFFFFFu;
            else
                sM.bank[b].localId = 0xFFFFFFFFu;
            sM.ended[b]++;
            sC.soundOwner = b;
            cSSXAudio_BigChallengeFailed(cAudioInterface_bxAudio(), true);    // (its music, on its machine)
            sC.soundOwner = -1;
            Notify(b, kNoticeEnded);
        }
        if (First())
            HostLog("ctm", "co-op: section %d unloaded at tick %d: rider %d's bank %s%s", section, Tick(), b,
                    held ? "(held: the game's unload)" : "", local ? "; its running Big Challenge ended" : "");
    }
}

extern "C" void PcHook_career_event_rider(struct cRider* rider, int on)
{
    if (!On() || !sM.ready || sC.inUpdate)
        return;                             // (in the scripts' update the bank's own rider is placed: no swap there)
    if (!on) {
        if (sC.eventWas >= 0)
            SwitchTo(sC.eventWas);
        sC.eventWas = -1;
        return;
    }
    const int idx = rider ? rider->mAIIndex : -1;
    if (sC.eventWas >= 0 || idx < 0 || idx >= kRiders || idx == sM.cur)
        return;                             // (in its pass: its bank is held)
    sC.eventWas = sM.cur;
    SwitchTo(idx);
}

extern "C" int PcCtmMissionRunning(int rider)
{
    if (!On() || !sM.ready || rider < 0 || rider >= kRiders)
        return 0;
    const unsigned int id = LocalOf(rider);
    return id != 0xFFFFFFFFu && Runs(rider, id);
}

extern "C" int PcCtmMissionHolds(int rider)
{
    return On() && sM.ready && rider >= 0 && rider < kRiders && LocalOf(rider) != 0xFFFFFFFFu;
}

extern "C" int PcCtmMissionAsks(int rider)
{
    return On() && sM.ready && rider >= 0 && rider < kRiders && sM.offer[rider] >= 0;
}

extern "C" int PcCtmMissionMenu(int what)
{
    const int view = PcNetViewRider();
    if (!sC.on || view < 0 || view >= kRiders || (what != kActRestart && what != kActQuit))
        return 0;
    HostLog("ctm", "co-op: this rider's %s at tick %d", what == kActQuit ? "Quit Challenge" : "Restart Challenge",
            Tick());
    Ask(view, 0, 0, what);
    return 1;
}

extern "C" void PcCtmMissionLocationLeft(int rider)
{
    cWScriptMan* wm = WM();
    if (!On() || !sM.ready || !wm || rider < 0 || rider >= kRiders || sC.inUpdate)
        return;
    const int was = sM.cur;
    if (sM.offer[rider] >= 0) {
        const bool retry = sM.offerKind[rider] == kOfferRetry;
        if (First())
            HostLog("ctm", "co-op: rider %d left its location at tick %d: its %s of Big Challenge %d gone", rider,
                    Tick(), retry ? "retry card" : "offer", sM.offer[rider]);
        sM.offer[rider] = -1;
        if (retry) {                        // (the failed one stayed the local mission, as the card's: given up, no reset)
            SwitchTo(rider);
            wm->LocalMissionId = 0xFFFFFFFFu;
            SwitchTo(was);
        }
    }
    const unsigned int id = LocalOf(rider);
    if (id == 0xFFFFFFFFu || !Runs(rider, id))
        return;
    SwitchTo(rider);                        // as the give-up's command (kLocalMissionCmd_Cancel), without its reset:
    wm->doMissionCmd(id, kMissionCmd_End, rider);   // the rider rides on into its new location
    wm->LocalMissionId = 0xFFFFFFFFu;
    wm->LocalMissionCmd = kLocalMissionCmd_None;
    cWScriptMan_updateWorld(wm);
    cSSXAudio_BigChallengeFailed(cAudioInterface_bxAudio(), true);    // its music ended, no fail sound (its machine)
    SwitchTo(was);
    sM.ended[rider]++;
    if (First())
        HostLog("ctm", "co-op: rider %d left its location at tick %d: its Big Challenge %u ended (the partner's bank "
                "untouched)", rider, Tick(), id);
    Notify(rider, kNoticeEnded);
}

extern "C" int PcCtmMissionCardOpen(void)
{
    const int view = PcNetViewRider();
    return sC.on && On() && view >= 0 && view < kRiders && sM.offer[view] >= 0 && CardShown();
}

extern "C" int PcCtmMissionCard(struct PcCard* c)
{
    const int view = PcNetViewRider();
    if (!sC.on || !On() || view < 0 || view >= kRiders || sM.offer[view] < 0 || !c)
        return 0;
    if (PcNetSessionOn() && PcNetConfirmedTick() < sM.offerTick[view])
        return 0;                               // (a rollback may still undo it)
    snprintf(c->head, sizeof c->head, "BIG CHALLENGE");
    if (sM.offerKind[view] == kOfferRetry) {    // round K10b: the failed card's (cOVState_BIGCHALLENGE_FAIL)
        snprintf(c->line[0], sizeof c->line[0], "Failed");
        snprintf(c->buttons, sizeof c->buttons, "@cross Retry   @triangle No");
    } else {
        MissionName((unsigned int)sM.offer[view], c->line[0], sizeof c->line[0]);
        snprintf(c->buttons, sizeof c->buttons, "@cross Start   @triangle No");
    }
    c->key = 20 << 24 | (sM.offerTick[view] & 0xFFFFFF);
    c->sound = kPcUiAsk;
    sC.shownNs = HostMonotonicNs();
    return 1;
}

extern "C" int PcCtmMissionNowOf(int rider, struct PcCtmMissionNow* out)
{
    memset(out, 0, sizeof *out);
    out->id = -1;
    if (!On() || !sM.ready || rider < 0 || rider >= kRiders)
        return 0;
    out->passes = sM.passes[rider], out->fails = sM.fails[rider], out->ended = sM.ended[rider];
    if (!PcCtmMissionRunning(rider))
        return 1;
    out->id = (int)LocalOf(rider);
    MissionName((unsigned int)out->id, out->name, sizeof out->name);
    const cWScriptManState& s = rider == sM.cur ? *static_cast<const cWScriptManState*>(WM()) : sM.bank[rider].state;
    char* p = out->progress;
    const int size = (int)sizeof out->progress;
    int n = 0;
    if (s.MissionCountEnable)
        n = snprintf(p, sizeof out->progress, s.MissionCountMax > 0 ? "%d / %d" : "%d", s.MissionCount,
                     s.MissionCountMax);
    else if (s.MissionPointsEnable)
        n = snprintf(p, sizeof out->progress, s.MissionPointsGoal > 0 ? "%d / %d" : "%d", s.MissionPoints,
                     s.MissionPointsGoal);
    if (s.MissionTicksEnable && s.MissionTicks >= 0 && n >= 0 && n < size - 12) {
        const int seconds = (s.MissionTicks + (s.MissionTicksDir < 0 ? 59 : 0)) / 60;
        snprintf(p + n, (size_t)(size - n), "%s%d:%02d", n ? "   " : "", seconds / 60, seconds % 60);
    }
    return 1;
}
