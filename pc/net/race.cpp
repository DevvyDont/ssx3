// pc/net/race.cpp: a race from a descriptor, the same on every machine from its load barrier (online N1, round N1A;
// docs/online/RACE.md, DESIGN.md §4.4, §5, §6 changes 11-13, COVERAGE.md §5-6). Host build only.
//
// Nothing here runs without a descriptor race (SSX3_RACE at boot, or PcRaceLoad): offline play stays classic.
//  - The load: the debug front end's menu (hook race_fe) writes the descriptor into the back end and starts the game
//    as its Start does (src/fe/debugfe.cpp); SSX3_RACE boots into the debug front end (src/main/ssxapp.cpp).
//  - The seeds (race_seed, in cGame::load where the offline game seeds GMsrand(BXrand())): the 2003 online game's own
//    sequence, AIsetseed(the server's AIRandSeed[6]) then GMsrand(AIrand()), with AIRandSeed from the race seed; plus
//    the per-rider AIrand streams of DESIGN §4.4 (the override of AIrand below, the rider set by the hook ai_rider).
//  - The views (race_views, race_camera, race_players): one full-screen view on the local slot's rider, the other
//    machines' humans remote (mIsLocal 0, mViewIndex -2), as the 2003 online game had it for its guest.
//  - The load barrier and the intro (race_hold, cGame::update's entry): the game holds every frame once the race has
//    entered its pre-race (PreEvent) until PcRaceStart; with intro 1 the intro then ends at the release through the
//    overlay manager's "next overlay" (what the 2003 online game's overlay timeout did), so the countdown starts on
//    the same tick everywhere.
//  - The input (tick_input): before each simulated tick every human slot's cInputPad is rebuilt from the slot's pad
//    state of the previous tick and its sample for this tick (cInputPad::update, the game's own edge logic), so a
//    rider's pad is a function of its samples alone, whichever machine runs it and however its frames fell.
//  - The scripts' cast (script_cast, round N1F): the game draws the cast of its animation scripts (which pre-race or
//    in-race script, which actor variation) from BXrand, the presentation's stream, which the views and a reload
//    draw differently. In a descriptor race those draws come from a stream of the race's own, seeded from the race
//    seed and rolled back with the game (RACE.md section 3, "BXrand").
//  - The results (round N3D, RACE.md section 12): after the race an interactive process shows the game's own results
//    (PostEvent's overlays over the post-race replay; no simulation is shared from the race's end on) with the 2003
//    network game's menu (one choice, leave: hooks net_results_menu, net_results_leave), then goes back to the menus
//    by the player's choice or after SSX3_RACE_RESULTS seconds (default 30; 0: at once, as before). Every process
//    logs the race's standings at its end (the places and the final scores, simulation state), so the machines'
//    results can be compared.
//  - The results' replay (round G2, RACE.md section 12): the post-race replay re-simulates the race from its frames
//    and the human's recorded commands, so it must draw what the race drew and read the attributes it read. The
//    per-rider AIrand streams and the cast's stream go with each replay frame (hooks replay_frame_save and
//    replay_frame_restore, next to the AIrandom state the frame keeps), and every tick from the race's end to the
//    leave runs on the race's pinned profiles and attributes, the player's own being back between the ticks (for
//    the results' overlays and saves). Without either, the replay left the race's path and a recorded command
//    replayed in another control state read a grab id past kGrabDB: the second-race crash of rounds R2C2 / R2D.
//    Round RP1 (SESSION.md 26.5): the race's tables are live state from tick to tick, not a copy of its end: the
//    profiles hold the riders' aggression (cBEAggressionInterface: a bump or a punch raises it, the AI's group
//    update reads it), which the replay's frames restore and its ticks change as the race's did.
//  - The sound (round N3D): each machine has one view, so the split screen's side pan is off (hook snd_one_view) and
//    another machine's human speaks as an AI rider does (snd_speaker); split screen is unchanged.
#include <stdarg.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/focusbox.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/bedbprofile.h"
#include "be/beintoption.h"
#include "be/beintscore.h"
#include "be/beintbagt.h"
#include "fe/bxloadindicator.h"
#include "fe/ovstate.h"
#include "fe/ovstatemanager.h"
#include "input/input.h"
#include "input/inputpad.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamestate.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "replay/replaycache.h"
#include "ai/ridermetrix.h"
#include "be/beintnetwork.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "scripter/ssxscriptengine.h"

#include "../../host/plat/eekernel.h"
#include "freeride.h"
#include "podium.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"
#include "../hub/hub.h"
#include "../ctm/shop.h"
#include "format.h"
#include "leaver.h"
#include "heapbase.h"
#include "marathon.h"
#include "race.h"
#include "replayview.h"
#include "track.h"
#include "rollback.h"
#include "teamui.h"
#include "nethub.h"
#include "watchsound.h"
#include "../ctm/coophud.h"
#include "../ctm/coopmission.h"
#include "../ctm/event.h"
#include "../ctm/heatbody.h"
#include "../ctm/event_trick.h"
#include "../ctm/world.h"

extern "C" int PcFreeCamHold(struct cGame* game);             // pc/freecam.cpp (round FCAM: the freeze)
extern "C" void PcPreRaceBegin(int on, int world);              // pc/net/prerace.cpp (round N3G)
extern "C" void PcPreRaceLoadFrame(struct cGame* game, int preTicks);
extern "C" unsigned long long PlatNetNowNs(void);   // host/plat/udp.h (round OL3: the intro's first tick, logged)
extern "C" void PcPreRaceHeldFrame(struct cGame* game);
extern "C" void PcNetMatchGapFrame(struct cGame* game, int loading);  // pc/net/match.cpp (round HS)
extern "C" void PcNetMatchMusicFrame(struct cGame* game);               // pc/net/match.cpp (round HS)
extern "C" void PcNetGlueMusicPreEventDone(void);                       // pc/net/netglue.cpp (round MA)
extern "C" int PcNetMatchStandingsUp(struct cGame* game);               // pc/net/match.cpp (round HS)
extern "C" void PcPreRaceRelease(void);
extern "C" void PcPreRaceEnd(void);
extern "C" void PcFreestyleFrameSave(const void* frame);      // pc/tracks/freestyle.cpp (round T5F5)
extern "C" void PcFreestyleFrameRestore(const void* frame);

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int setenv(const char* name, const char* value, int overwrite);
extern "C" int atoi(const char* s);
extern "C" void PcNetLogKeep(int ticks);       // pc/net/netgame.cpp (round K2)
extern "C" int PcNetGlueBot(struct cGame* game, int rider, float* v);  // pc/net/netglue.cpp
extern "C" int PcNetSessionOn(void);           // pc/net/netgame.cpp (round K5)
extern "C" double strtod(const char* s, char** end);
extern "C" void* malloc(unsigned int n);
extern "C" void* realloc(void* p, unsigned int n);
extern "C" void free(void* p);
extern "C" void qsort(void* base, unsigned int n, unsigned int size, int (*cmp)(const void*, const void*));
extern "C" void exit(int code) __attribute__((noreturn));
extern cBERaceDB cBELibrary_raceDB;                     // the submitted race (cBENewRaceInterface::submit)
extern cBECharProfileDB cBELibrary_profileLib[][10];    // be/belibrary, [3][10]: players 1, 2, the computers
extern tBEStatDB cBEStatInterface_currentStat[][10];    // be/beintplayer, [3][10]: the attributes a race reads
extern unsigned char cBEBAGTInterface_stagedTricks[];   // be/beintbagt, [3][10] records of 0x1FE: the riders' ubers
extern tBEStatDefault cBELibrary_statDefault[];         // be/belibrary: each character's start and maximum levels
extern char cBELibrary_highScores[];                    // be/belibrary: the 26 top-5 tables (the options save's)
extern "C" void* cBELibrary_getHighScoreTable(int location, int event)
    __asm__("getHighScoreTable__10cBELibraryii");    // be/belibrary: one of them, or null
int cBELibrary_getProfileIndex(int index);              // be/belibrary: a race rider's profile (2: a computer)
signed char cBELibrary_getCharacterID(int index);       // be/belibrary: a race rider's character
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" char* cBECharacterInterface_getShortNameByCharacter(void* iface, int character, int cheat)
    __asm__("getShortNameByCharacter__21cBECharacterInterfaceii");
extern int cBENewRaceInterface_bIsBamLocation;
extern "C" unsigned int AIrandom[6];                    // bx/bxrandom.cpp: the AI's shared generator (cBxPseudoRng)
extern "C" unsigned int BXrandom[6];                    // bx/bxrandom.cpp: the main (presentation) generator's state
extern "C" void cBxPseudoRng_Seed(unsigned int* state, unsigned int seed);
extern "C" unsigned int cBxPseudoRng_NextInt(unsigned int* state);
extern "C" void GMsrand(unsigned int seed);
void BXsrand(unsigned int seed);                        // bx/bxrandom.cpp: the main (presentation) generator
void AIsetseed(void* state);                            // bx/bxrandom.cpp: AIrandom = the 0x18 bytes at @p state
unsigned int AIrand();
extern "C" void cCamera_switchChaseControllerTargetRider(void* camera, void* rider)
    __asm__("switchChaseControllerTargetRider__7cCameraP6cRider");
extern "C" void cGame_exit(void* game, int toFrontEnd);
extern int cGameModeMan_iRanking[];                     // main/gamemode: each rider's place (0-based)
extern int cGameModeMan_iCharRank[];                    // main/gamemode: the rider in each place
extern "C" int cAI_isRaceFinished(void* ai)
    __asm__("isRaceFinished__3cAI");            // ai/ai: every human has crossed the finish line
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash) __asm__("getObjectByHashName__9cUIScreenUi");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" int cBERules_getMaxDelaySecs();             // be/beintoption: the largest head start of the rules
extern "C" void cOVState_triggerTextFade(void* state, char* objName, char* animName)
    __asm__("triggerTextFade__8cOVStatePcT1");
extern "C" void cUIState_hideObjSafe(void* state, char* name) __asm__("hideObjSafe__8cUIStatePc");
extern "C" void cUIState_showObjSafe(void* state, char* name) __asm__("showObjSafe__8cUIStatePc");
extern char str_riderpct_d[];           // "rider%d": a results row's name (cOVState_FINAL_STANDINGS)
extern char str_timePointspct_d[];      // "timePoints%d": its time or score
extern char str_at_TextPulseWhiteOrange[];  // the rows' highlight: the human's row pulses white and orange
extern char str_gold[];                 // the results' medal icons, one each, by the first three rows
extern char str_silver[];
extern char str_bronze[];
extern char str_title_b[];              // "title": the results' title
extern char str_helptext_b[];           // "helptext": its help line
extern char str_kT_OVRCMNMultiPlayResults[];    // the title of the network game's results (game path 2)
extern const char str_ReplayCache[];    // the replay caches' memory tag
// the game's tagged operator new (cMemMan_alloc), as cReplay::addCache allocates a cache
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" unsigned int cMemMan_internalBlockSize(void* block);     // round N10: a heap block's usable size
extern const char str_CmdFrame[];       // a replay cache's command buffer's memory tag
// the game's operator new as cReplayCache::cReplayCache calls it (size, tag, flags, d; round N11)
void* PcCacheNew(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" void* cMemMan_internalResizeBlock(void* old, unsigned int size);
extern "C" void MUTEX_lock(void* mutex);
extern "C" void MUTEX_unlock(void* mutex);
extern void* cMemMan_m_mutex[16];

namespace {

enum {
    kRing = 256,                    // ticks of input kept per slot (PcRaceSetInput / PcRaceGetInput)
    kPadRing = 64,                  // ticks of rebuilt pad states per slot (a re-simulated tick's previous one)
    kHumans = cAI::kMaxPlayers,     // cAI::Players: the host's 6 (online N2: a human per rider)
    kAppInputs = 2,                 // cSSXApp::Inputs, InputPads, InputMaps (cPadDevice::construct's 2 ports)
    kStart = 1,                     // pad value 1: Start (host/plat/input.c StateToValues)
    kOVStatusGotoNext = 1,          // tOVManagerStatus: the overlay manager's "next overlay"
    kSlowTickNs = 8000000,          // round DP: a tick at least this long is logged (the A3 gate's p99 bound, 8 ms)
    kSlowTickLogs = 32,             // round DP: the most slow-tick lines a race logs
    kPeriodNs = 16683333,           // round DP: the NTSC vblank, the deadline's period (pc/net/netgame.cpp)
    kCostBuckets = 5000,            // round K2: a world segment's cost histogram: 10 us buckets to 50 ms (and past)
    kCostBucketNs = 10000,
    kWorldLogKeep = 3600,           // round K2: a world segment's frame-log window (a minute; CTM3_TECH.md 4.3)
    kCoopPodiumMost = 90,           // round COSCREEN: a co-op event's results: a podium without a list after it (s)
    kCoopAwards = 12,               // ... the awards' list's time (s)
    kCrossButton = 0x4000,          // round CF: the DualShock's Cross (PlatInputTestPress's button word)
    kTestPressFrames = 4,           // round CF: a test press's pad samples (a press needs about 4 held)
};

enum Phase { kIdle, kRequested, kLoading, kBarrier, kRunning };

/** The per-rider AIrand streams and the cast's stream: restored with the game by the rollback (one page,
 *  PcRaceRollRange). */
struct RollState {
    unsigned int rider[kPcRaceSlots][6];    // cBxPseudoRng states, by the rider's mAIIndex
    int on;                                 // 1 while a descriptor race with per-rider streams is loaded
    int cur;                                // the rider being updated (cAI::update's passes), -1 between them
    unsigned int cast[6];                   // the scripts' cast stream (cBxPseudoRng; script_cast)
    int castOn;                             // 1 while a descriptor race is loaded (from its race_seed)
    int leavers;                            // round DR1: the slots the event ended without (pc/net/leaver.cpp)
    int leaverTime[kPcRaceSlots];           // and, by the rider, a Race's time for it at that end (0: none)
    PcFinishClock finishClock;              // round DR2: the time the riders out still have (pc/net/leaver.cpp)
    char pad[4096 - kPcRaceSlots * 6 * 4 - 8 - 6 * 4 - 8 - kPcRaceSlots * 4 - sizeof(PcFinishClock)];
} __attribute__((aligned(4096)));
RollState sRoll;

/** Round G2: the streams of sRoll at one replay frame's save (replay_frame_save), by the frame. */
struct FrameStreams {
    const struct cBxReplayFrame* frame;     // the replay frame (0: a free entry)
    unsigned int rider[kPcRaceSlots][6];    // sRoll.rider at the save
    unsigned int cast[6];                   // sRoll.cast at the save
};
const int kFrameStreams = 64;               // more than a cReplay's 16 frames plus the playback manager's own
FrameStreams sFrameStreams[kFrameStreams];
int sFrameStreamsNext;                      // the entry taken when none is free (round robin)

/** The cast scope (script_cast): nesting depth, and BXrandom's state while the cast stream stands in for it. */
struct CastScope {
    int depth;
    unsigned int saved[6];
    unsigned int draws;             // cast scopes run on the race's stream this race (the log)
    int scramble;                   // SSX3_RACE_BX_SCRAMBLE (a test): BXrandom scrambled every frame and tick
    unsigned int scrambles;
    int off;                        // SSX3_RACE_CAST=0 (a test's control): the cast draws BXrand as offline
};
CastScope sCast;

/**
 * The input of a human past the app's two (slots 2-5 of a descriptor race; race_player_input): a cInput with a pad of
 * its own. Host memory, outside the game heap: every machine builds the same, and the input feed rebuilds the pad from
 * the slot's samples at each tick it simulates (re-simulated ones too), so the rollback never needs to restore it.
 */
struct SlotInput {
    cInputPad pad;
    cInput in;
    SlotInput() : pad(), in(&pad, 0) {}
};

/** Slot @p slot's SlotInput (built at the first call: InitPlayers of the first race with that many humans). */
SlotInput* SlotInputOf(int slot)
{
    static SlotInput sIn[kHumans];
    return &sIn[slot];
}

/** One slot's sample of one tick (the input timeline). */
struct Tagged {
    int tick;                       // -1: empty
    PcPadSample s;
};

/** An input file's samples of one slot: (tick, sample) in tick order, each holding until the next. */
struct FileTrack {
    int n, cap;
    int* tick;
    PcPadSample* s;
};

struct State {
    Phase phase;
    PcRaceDesc desc;
    int local;                      // the local human's slot, -1 none (the server)
    int view;                       // the slot whose rider the view follows (the local one, 0 on the server)
    int spectator;                  // round SV1: a live spectator's race: the local slot only presented
    int autoStart;                  // SSX3_RACE: leave the barrier at once
    int started;                    // PcRaceStart called
    int finished;                   // the flow reached the results
    int introEnded;
    int countdown;                  // round N3F: the countdown's first frame logged (the pre-race's length)
    int preTicks;                   // round N3F: the pre-race's ticks (AI states 2-3, before the countdown)
    int loadTicks;                  // round IS: every tick before the countdown (the track start's opening too)
    int atFinish;                   // the game flow has reached the finish line (Finishline)
    int leaving;                    // cGame_exit called after the race
    int abort;                      // PcRaceAbort: leave the race at the next frame (online N1C)
    int offset;                     // PcRaceTick = cAI::AITick + offset
    int offsetPre;                  // the offset before the AI tick's reset at the countdown
    int resetTick;                  // the race tick of the first tick after that reset (INT_MAX before it)
    int resetSeen;                  // the AI tick's reset at the countdown has been taken into the offset
    int lastAITick;
    int skipFrame;                  // PcRaceSkipFrame: this frame's update is skipped
    unsigned long long skippedFrames;   // frames skipped by PcRaceSkipFrame (the cost line)
    int curTick;                    // PcRaceTick
    int loggedTick;                 // the input log's newest tick
    int races;                      // descriptor races started in this process
    int padTick[kHumans][kPadRing];
    FileTrack file[kPcRaceSlots];   // SSX3_REMOTE_PAD / SSX3_LOCAL_PAD
    int localFromFile;
    FILE* log;                      // SSX3_RACE_INPUT_LOG
    PcPadSample logged[kPcRaceSlots];
    // the cost (server: the p99 tick time)
    unsigned long long frameNs;
    unsigned int* tickNs;
    int nTicks, capTicks;
    int costBounded;                // round K2: a world segment: the cost's samples in costHist (bounded), not tickNs
    unsigned int* costHist;         // kCostBuckets of kCostBucketNs each, the last one: everything past
    unsigned long long costSum;
    unsigned int costMax;
    int costSlow, costOver;
    int slowLogged;                 // round DP: the slow-tick lines logged this race (kSlowTickLogs)
    unsigned long long heldFrames;
    unsigned long long barrierNs;   // round N3G: when the barrier was reached (the start's log: the wait)
    int focusMax, boxesMax;         // the most focus instances and boxes at a tick end (cFocusMan: 512 / kMaxBoxes)
    // round N3D: the results after the race (an interactive process), then the menus
    int results;                    // the results are on (from the race's end to the player's choice or time-out)
    unsigned long long resultsNs;   // when they began
    int resultsOverlay;             // the overlay on top at the last frame (each change is logged)
    unsigned long long resultsListNs;   // round COSCREEN: a co-op event's: when their first list came (0: not yet)
    int resultsReady;               // ... this player is done with them
    int resultsAwards;              // ... the awards' list was sent on
    int resultsPressed;             // round CF: SSX3_RESULTS_PRESS's presses made in these results (ResultsPress)
    char leaveWhy[80];              // round CF: a leave asked inside a game frame, done at its end (LeaveAsk)
    int heatBase;                   // round OL1a: the race tick the barrier's release starts (a later heat's: E + 1)
    int restarted;                  // round SR1: the event restarted (pc/net/match.cpp): no first heat's drop-in
    int dropIn;                     // round HB: this heat's barrier was the drop-in's (pc/net/dropin.cpp); round HB4:
                                    // kDropIn* (below)
};
State s;

/** Round HB4: State::dropIn, this heat's start (pc/net/dropin.cpp). */
enum {
    kDropInNone = 0,                ///< the gate's start (or a Marathon run's own)
    kDropInHelicopter = 1,          ///< round HB: the barrier in the helicopter's drop, the 3-2-1 over it (heat 1)
    kDropInLater = 2                ///< round HB4: a later heat: held in the air from its restart, the gate's 3-2-1
};

/**
 * Round N5: State's two rings, on the heap (sRings, 404 KB: host buffers over 64 KB live there, docs/port/BOOT.md
 * "Memory layout"), allocated at the first race's load. Only copies of their entries leave race.cpp.
 */
struct Rings {
    Tagged in[kPcRaceSlots][kRing];     // the inputs' timeline (PcRaceSetInput / PcRaceGetInput)
    cInputPad pads[kHumans][kPadRing];  // the rebuilt pad states by tick (padTick: which tick each holds)
};
Rings* sRings;

// SSX3_RACE: a comma-separated list of descriptor files, run one after the other in this process
char sRaceList[1024];
// The character profiles (stats, gear, the riders' relations: cBEAggressionInterface) a descriptor race rides with:
// the boot's on every machine, whatever careers or earlier races changed; the player's own are put back after it.
// (Raw bytes: cBECharProfileDB has a destructor, which an array of copies would run at exit.)
// Round N5: the four tables of kProfileBytes (116 KB each) are on the heap, each allocated at its first use (Table).
enum { kProfileBytes = 3 * 10 * sizeof(cBECharProfileDB) };
unsigned char* sBootProfiles;
unsigned char* sOwnProfiles;
// Round H3: My Rules (cBERules_mRules: the AI's head start and the other race options a save keeps) are pinned with
// the profiles: the boot's on every machine, the player's own put back after the race (HUB.md 14.7's open item).
tBERuleOptionDB sBootRules, sOwnRules, sRaceRules, sTickOwnRules;
// Round N3F: the attributes the race reads are not the profiles' statDB but cBEStatInterface's working copy
// (currentStat, [3 profiles][10 characters]; cBEStatInterface::discard fills it from the profiles, submit writes it
// back), which a career or a save in this process leaves as it was: pinned with the profiles.
enum { kStatBytes = 3 * 10 * sizeof(tBEStatDB) };
unsigned char sOwnStats[kStatBytes];
// Round DS (SESSION.md section 37): the uber tricks a race rides with are not the profiles' trick records either but
// the BAGT interface's staged copy of them (cBEBAGTInterface_stagedTricks, [3 profiles][10 characters] records of
// 0x1FE bytes: cBEBAGTInterface::discard fills it from the profiles' mTrickChoices; a save's load and the uber-trick
// store change it), which cBEBAGTInterface::chooseUberVar reads: a career's store choice made a player's uber at level
// 5 another animation on their machine than on the server's (r0.mat at tick 2490, 0.6.2). Pinned with the profiles: the
// boot's records, then each human's own choice from the descriptor (PcRaceDesc::ubers, ApplyUbers).
enum { kTrickRecordBytes = 0x1FE, kTrickBytes = 3 * 10 * kTrickRecordBytes };
unsigned char sOwnTricks[kTrickBytes];
// Round RS (fork issue #11): the top-5 tables (cBELibrary_highScores: 26 tables of 5 entries of 20 bytes, the options
// save's, which the records screen saves). An event's end enters the scores of its slots 0 and 1 (the game's two human
// profiles, cBEScoreInterface::processEventRiderStats), whoever plays here, ridden on maxed stats: the player's own
// tables are kept with the profiles and put back at the race's end and again at its leave.
enum { kHighScoreEntry = 20, kHighScoreBytes = 26 * 5 * kHighScoreEntry };
unsigned char sOwnHighScores[kHighScoreBytes];
int sHighScoresKept;
// Round RS: the six player records the descriptor overwrites (cBELibrary_playerDB: the career save's rider name, the
// options save's vibration and control map; cBENewPlayerInterface_tempPlayers: the front end's copy). The player's
// own are kept at the race's first load and put back at its leave (after the results, whose replay reads them).
enum { kPlayerBytes = 6 * sizeof(cBEPlayerDB) };
unsigned char sOwnPlayers[kPlayerBytes], sOwnTempPlayers[kPlayerBytes];
int sPlayersKept;
int sProfilesPinned;
// Round G2: the race's profiles and attributes, kept from its end to the leave for the results' ticks (the post-race
// replay re-simulates the race), and the player's own while a tick runs on them. Round RP1: each results tick's
// changes stay in the race's set (RaceTablesOut), and a replay frame's restore writes into it (replay_frame_restore).
unsigned char* sRaceProfiles;
unsigned char sRaceStats[kStatBytes];
unsigned char sRaceTricks[kTrickBytes];      // round DS: the race's staged trick records, as sRaceStats
unsigned char* sTickOwnProfiles;
unsigned char sTickOwnStats[kStatBytes];
unsigned char sTickOwnTricks[kTrickBytes];
int sResultsTables;                         // 1: the race's tables are kept (its end to the leave)
int sResultsTablesIn;                       // 1: a results tick runs on them (tick_input to tick_end)

/**
 * Round N5: profile table @p *t (kProfileBytes), allocated at its first use. The game never holds its address: its
 * bytes are copied into and out of cBELibrary_profileLib.
 * @return the table
 */
unsigned char* Table(unsigned char** t)
{
    if (!*t && !(*t = (unsigned char*)malloc(kProfileBytes)))
        HostFatal("race", "no memory for a profile table (%u bytes)", (unsigned int)kProfileBytes);
    return *t;
}

/**
 * Round N3F: holds every pad of this machine neutral (PlatInputSetNeutral) from a descriptor race's load through its
 * pre-race to the countdown (cGFGateState), with desc.intro 1. The pre-race (about 420 ticks of AI states 2-3, the
 * event's opening, before the load barrier) runs on each machine alone, before the networked ticks: a local press
 * there (Cross, the PS2's skip) cut it short on that machine, its riders settled less, and the countdown started
 * from their other ground contacts (the user's r2.ground desync at tick 30; RACE.md section 3). Round DS1: free rides
 * and career worlds too (desc.intro 0), from the load to the barrier's release: a new career's first visit opens with
 * the helicopter, and a Cross there did the same. Logs each change.
 */
void SetPadHold(int on)
{
    static int sOn;
    if (on == sOn)
        return;
    sOn = on;
    PlatInputSetNeutral(on || PcReplayViewOn());    // round RP1: a replay viewer's game gets no input at all
    HostLog("race", "pads %s", on ? "held neutral (the load and the pre-race)"
            : PcReplayViewOn() ? "still neutral (a replay: the viewer reads the presses)" : "live");
}

/**
 * Round RS (fork issue #11): the player's own top-5 tables back (no-op when none are kept), the race's entries logged.
 * @param when where (the log's)
 */
void RestoreHighScores(const char* when)
{
    if (!sHighScoresKept)
        return;
    int changed = 0;
    for (int e = 0; e < kHighScoreBytes / kHighScoreEntry; e++)
        changed += memcmp(cBELibrary_highScores + e * kHighScoreEntry, sOwnHighScores + e * kHighScoreEntry,
                          kHighScoreEntry) != 0;
    if (!changed)
        return;
    memcpy(cBELibrary_highScores, sOwnHighScores, kHighScoreBytes);
    HostLog("race", "the records: %d entries of the top-5 tables the race took put back (%s): online records are not "
            "the player's", changed, when);
}

/**
 * Round RS: the player's own six player records back after a descriptor race (no-op when none are kept), the
 * first record's name change logged (the career save's rider name).
 * @param when where (the log's)
 */
void RestorePlayers(const char* when)
{
    if (!sPlayersKept)
        return;
    sPlayersKept = 0;
    const int changed = memcmp(cBELibrary_playerDB, sOwnPlayers, kPlayerBytes) != 0
                        || memcmp(cBENewPlayerInterface_tempPlayers, sOwnTempPlayers, kPlayerBytes) != 0;
    char was[13] = "", own[13] = "";
    memcpy(was, cBELibrary_playerDB[0].strUserName, 12);
    memcpy(cBELibrary_playerDB, sOwnPlayers, kPlayerBytes);
    memcpy(cBENewPlayerInterface_tempPlayers, sOwnTempPlayers, kPlayerBytes);
    memcpy(own, cBELibrary_playerDB[0].strUserName, 12);
    if (changed)
        HostLog("race", "the player records put back (%s): the first one's name \"%s\" (the race's) -> \"%s\" (the "
                "player's: the career save's rider name)", when, was, own);
}

/** Puts the player's own profiles and attributes back after a descriptor race (no-op when none are pinned). */
void UnpinProfiles()
{
    SetPadHold(0);
    PcPreRaceEnd();
    if (!sProfilesPinned)
        return;
    PcCtmSegmentEnd("the segment's end");   // round K1: a career segment's last commit, on its records (pc/ctm)
    RestoreHighScores("the race's end");
    memcpy(cBELibrary_profileLib, Table(&sOwnProfiles), kProfileBytes);
    memcpy(cBEStatInterface_currentStat, sOwnStats, sizeof sOwnStats);
    memcpy(cBEBAGTInterface_stagedTricks, sOwnTricks, kTrickBytes);      // round DS
    cBERules_mRules = sOwnRules;
    sProfilesPinned = 0;
}

/** Round G2: at the race's end, before UnpinProfiles: keeps the race's profiles and attributes for its results. */
void KeepRaceTables()
{
    if (!sProfilesPinned)
        return;
    memcpy(Table(&sRaceProfiles), cBELibrary_profileLib, kProfileBytes);
    memcpy(sRaceStats, cBEStatInterface_currentStat, sizeof sRaceStats);
    memcpy(sRaceTricks, cBEBAGTInterface_stagedTricks, kTrickBytes);     // round DS
    sRaceRules = cBERules_mRules;
    sResultsTables = 1;
}

/**
 * Round G2 (tick_input): a results tick runs on the race's profiles and attributes, the player's own set aside.
 * Round RP1: also a replay frame's restore (replay_frame_restore), so its aggression records land in the race's set.
 */
void RaceTablesIn()
{
    if (!sResultsTables || sResultsTablesIn)
        return;
    memcpy(Table(&sTickOwnProfiles), cBELibrary_profileLib, kProfileBytes);
    memcpy(sTickOwnStats, cBEStatInterface_currentStat, sizeof sTickOwnStats);
    memcpy(sTickOwnTricks, cBEBAGTInterface_stagedTricks, kTrickBytes);  // round DS
    memcpy(cBELibrary_profileLib, Table(&sRaceProfiles), kProfileBytes);
    memcpy(cBEStatInterface_currentStat, sRaceStats, sizeof sRaceStats);
    memcpy(cBEBAGTInterface_stagedTricks, sRaceTricks, kTrickBytes);
    sTickOwnRules = cBERules_mRules;
    cBERules_mRules = sRaceRules;
    sResultsTablesIn = 1;
}

/**
 * Round G2 (tick_end, PcRaceTickTablesOut): the player's own profiles and attributes back after a results tick.
 * Round RP1: the race's set first takes what the tick left in them. The profiles are not constant in a race: they
 * hold the riders' aggression toward each other (cBELibrary_profileLib[profile][character].mRelations, which
 * cBEAggressionInterface::applyAggression raises at a bump or a punch and cAI::UpdateGroupAI reads every 6 ticks:
 * the glance at an aggressive rival in cRider::checkForProximityAction, a computer's chase). A copy of the race's end
 * put back before every tick undid each replay tick's bumps and the replay frame's restore of them (written into the
 * player's own set), so the replay rode on other aggression than the race: a rival's glance the race played and the
 * replay did not, then that rider's own stream and path (SESSION.md 26.5). The PS2 has one set, which its replay
 * restores and changes as the race did.
 */
void RaceTablesOut()
{
    if (!sResultsTablesIn)
        return;
    memcpy(Table(&sRaceProfiles), cBELibrary_profileLib, kProfileBytes);
    memcpy(sRaceStats, cBEStatInterface_currentStat, sizeof sRaceStats);
    memcpy(sRaceTricks, cBEBAGTInterface_stagedTricks, kTrickBytes);     // round DS
    sRaceRules = cBERules_mRules;
    memcpy(cBELibrary_profileLib, Table(&sTickOwnProfiles), kProfileBytes);
    memcpy(cBEStatInterface_currentStat, sTickOwnStats, sizeof sTickOwnStats);
    memcpy(cBEBAGTInterface_stagedTricks, sTickOwnTricks, kTrickBytes);
    cBERules_mRules = sTickOwnRules;
    sResultsTablesIn = 0;
}

/** Round G2: the race's tables are dropped (the leave, the next load). */
void DropRaceTables()
{
    RaceTablesOut();
    sResultsTables = 0;
}

/** Round N3F: character @p c's row @p to at its maximum levels (tBEStatDefault's cMax*, 5 points a level). */
void SetMaxStats(tBEStatDB& to, int c)
{
    const tBEStatDefault& d = cBELibrary_statDefault[c];
    to.cSpeed = (signed char)(d.cMaxSpeed * 5);
    to.cAccel = (signed char)(d.cMaxAccel * 5);
    to.cTrick = (signed char)(d.cMaxTrick * 5);
    to.cEdging = (signed char)(d.cMaxEdging * 5);
    to.cSpin = (signed char)(d.cMaxSpin * 5);
    to.cToughness = (signed char)(d.cMaxToughness * 5);
    to.cStability = (signed char)(d.cMaxStability * 5);
}

/**
 * Round N3F (docs/online/HUB.md section 13, RACE.md section 3 "The attributes"): the attributes a descriptor race
 * rides with, the same on every machine whatever career, save or gear this process holds. With @p max (the
 * descriptor's stats_max, the default) every profile's every character gets its own maximum: tBEStatDefault's cMax*
 * levels at 5 points each, so each of cBEStatInterface's attribute fractions (level / the character's maximum) is 1.
 * Otherwise the boot profiles' own (cBEStatInterface::discard of the pinned profiles). Gear adds no attribute in SSX 3
 * (a bolt's equip points are its polygon budget: cBEBoltInterface::getUsedEquipPoints). Logs the points the
 * profiles' own tables hold (they differ between saves; the race's do not).
 */
void LoadStats(int max)
{
    int own[3] = {0, 0, 0};
    for (int p = 0; p < 3; p++) {
        for (int c = 0; c < 10; c++) {
            const tBEStatDB& o = cBELibrary_profileLib[p][c].statDB;
            own[p] += o.cSpeed + o.cAccel + o.cTrick + o.cEdging + o.cSpin + o.cToughness + o.cStability;
            if (max)
                SetMaxStats(cBEStatInterface_currentStat[p][c], c);
            else
                cBEStatInterface_currentStat[p][c] = o;
        }
    }
    HostLog("race", "stats: the profiles' own points (0, 1, computers) %d, %d, %d; the race's: %s", own[0], own[1],
            own[2], max ? "each character's maximum" : "the profiles' own");
}

/**
 * Round N8 (docs/online/SESSION.md section 23, HUB.md section 20): each slot's look from the descriptor (the hub's
 * lobby showed the riders in them; an AI rider's slot has none and keeps the boot profile's gear), built on the
 * character record its rider reads (cBELibrary_profileLib[its profile][its character]: a human's profile is its
 * human id, 0 or 1, a computer's 2) by the lobby's own rule (PcHubLookBuild), right after the boot's profiles are
 * copied in: before the riders load, on every machine the same (the server and every client parse one descriptor,
 * and the disc is the same: the data hash). The player's own profiles come back after the race (UnpinProfiles).
 * Gear is presentation (no attribute: LoadStats; the parts the rider wears and their texture files), but the records
 * are in the rollback's game data and the same everywhere. Two slots on one profile with one character share a
 * record: the first one's look stays. Logs each look with the hashes the lobby's scene logs ("look", "shown").
 */
void ApplyLooks(const PcRaceDesc& d)
{
    // on by default since round N9 (SESSION.md section 24: the load's crash with a large look on a race's second
    // rider was the record's stale flag-4 items, worn past cRider::parsePartsFromBuf's list); SSX3_NET_LOOKS=0 is the
    // off switch (a test's control, every machine alike: the looks are presentation)
    const char* on = getenv("SSX3_NET_LOOKS");
    if (on && *on == '0') {
        for (int i = 0; i < kPcRaceSlots; i++)
            if (d.look[i][0]) {
                HostLog("race", "looks: the descriptor's looks not applied (SSX3_NET_LOOKS=0)");
                break;
            }
        return;
    }
    // a test (round N9, SESSION.md 24.2): SSX3_NET_LOOK_SWEEP=1 or 2 gives every human the largest look its character
    // takes, the character's bolts shown by the rule in their order (1) or the reverse (2), the descriptor's looks
    // aside; each logs the parts the rule alone (no budget) and the points alone would reach, and the look's own
    const char* sweepEnv = getenv("SSX3_NET_LOOK_SWEEP");
    const int sweep = sweepEnv ? atoi(sweepEnv) : 0;
    static unsigned short sSweep[kPcRaceSlots][kPcRaceLookItems];
    int done[kPcRaceSlots], n = 0;
    for (int i = 0; i < kPcRaceSlots; i++) {
        const PcRaceSlot& o = d.slot[i];
        const unsigned short* look = d.look[i];
        if (sweep == 1 || sweep == 2) {
            if (i >= d.humans || o.character < 0 || o.character >= 10)
                continue;                   // (an AI slot's character comes at the load: the line-up)
            cBECharProfileDB* rec = &cBELibrary_profileLib[o.flags & 1][o.character];
            const int profile = o.flags & 1;
            int ruleParts = 0, pointsParts = 0, parts = 0;
            PcHubLookLargest(rec, profile, o.character, (sweep - 1) | 2, sSweep[i], &ruleParts);
            PcHubLookLargest(rec, profile, o.character, (sweep - 1) | 4, sSweep[i], &pointsParts);
            const int items = PcHubLookLargest(rec, profile, o.character, sweep - 1, sSweep[i], &parts);
            HostLog("race", "look sweep: slot %d (%s): %d items, %d parts worn (the rule alone: %d parts; the points "
                    "alone: %d)", i, PcHubCharacterName(o.character), items, parts, ruleParts, pointsParts);
            look = sSweep[i];
        }
        if (!look[0] || o.character < 0 || o.character >= 10)
            continue;
        const int profile = o.controller < 0 ? 2 : (o.flags & 1), key = profile * 10 + o.character;
        int shared = -1;
        for (int k = 0; k < n; k++)
            if (done[k] == key)
                shared = k;
        if (shared >= 0) {
            HostLog("race", "look: slot %d (%s, profile %d) shares its record with an earlier slot: that one's look",
                    i, PcHubCharacterName(o.character), profile);
            continue;
        }
        done[n++] = key;
        cBECharProfileDB* rec = &cBELibrary_profileLib[profile][o.character];
        int items = 0, first = -1, shown = 0;
        while (items < kPcRaceLookItems && look[items])
            items++;
        const int refused = PcHubLookBuild(rec, profile, o.character, look, &first);
        const unsigned int shownHash = PcHubLookShown(rec, &shown);
        HostLog("race", "look: slot %d (%s, profile %d): %d bolts (look %08x), %d refused (first %d); shown %08x of %d",
                i, PcHubCharacterName(o.character), profile, items, PcHubLookHash(look, o.character), refused,
                first, shownHash, shown);
    }
}

/** Round DS: the staged trick record of profile @p p, character @p c (85 grab entries of 6 bytes). */
unsigned char* Tricks(int p, int c)
{
    return cBEBAGTInterface_stagedTricks + (p * 10 + c) * kTrickRecordBytes;
}

/** Round DS: the grabs with ubers (kGrabDB's records with numUbers: L2, L1, R1, R2, L2 + L1, R1 + R2). */
const int kUberGrab[kPcRaceUberGrabs] = {kGrabButtons_L2, kGrabButtons_L1, kGrabButtons_R1, kGrabButtons_R2,
                                         kGrabButtons_L2L1, kGrabButtons_R1R2};

/** Round DS: a second-tier variant the uber-trick store offers for uber grab @p g (2 .. kGrabDB's numUbers - 1). */
int UberOk(int g, int v)
{
    return v >= 2 && v < kGrabDB[kUberGrab[g]].numUbers;
}

/**
 * Round DS (SESSION.md section 37): the uber tricks a descriptor race rides with, the same on every machine whatever
 * career, save or store choice this process holds: every profile's staged trick records from the pinned (boot)
 * profiles' mTrickChoices (cBEBAGTInterface::discard's copy, done here without the interface), then each human slot's
 * own second-tier variants from the descriptor (PcRaceDesc::ubers; 0: the character's default) on the record its
 * rider reads (its profile, 0 or 1, and character). Two humans on one profile with one character share a record: the
 * first one's choice stays (as ApplyLooks). Logs each human's ubers and how many of this machine's own differed (a
 * career's choice, the race's now).
 */
void ApplyUbers(const PcRaceDesc& d)
{
    int differ[3] = {0, 0, 0};
    for (int p = 0; p < 3; p++)
        for (int c = 0; c < 10; c++) {
            differ[p] += memcmp(Tricks(p, c), cBELibrary_profileLib[p][c].mTrickChoices, kTrickRecordBytes) != 0;
            memcpy(Tricks(p, c), cBELibrary_profileLib[p][c].mTrickChoices, kTrickRecordBytes);
        }
    HostLog("race", "uber tricks: this machine's staged trick records that differ from the boot profiles' (profiles 0, "
            "1, computers): %d, %d, %d of 10; the race's: the boot's, then the humans' own", differ[0], differ[1],
            differ[2]);
    int done[kPcRaceSlots], n = 0;
    for (int i = 0; i < d.humans && i < kPcRaceSlots; i++) {
        const PcRaceSlot& o = d.slot[i];
        if (o.controller < 0 || o.character < 0 || o.character >= 10)
            continue;
        const int profile = o.flags & 1, key = profile * 10 + o.character;
        int shared = 0, own = 0, set = 0;
        for (int k = 0; k < n; k++)
            shared |= done[k] == key;
        unsigned char* rec = Tricks(profile, o.character);
        const unsigned char* mine = sOwnTricks + (rec - cBEBAGTInterface_stagedTricks);
        char line[96];
        int m = 0;
        for (int g = 0; g < kPcRaceUberGrabs; g++) {
            unsigned char* b = rec + kUberGrab[g] * 6 + 1;     // the entry's second chosen-variant byte
            if (!shared && d.ubers[i][g]) {
                *b = d.ubers[i][g];
                set++;
            }
            own += mine[kUberGrab[g] * 6 + 1] != *b;
            m += snprintf(line + m, sizeof line - (size_t)m, " %d", *b);
        }
        if (!shared)
            done[n++] = key;
        HostLog("race", "the race's uber tricks: slot %d (%s, profile %d):%s (%s); this machine's own record differs "
                "in %d", i, PcHubCharacterName(o.character), profile, line, shared ? "shares an earlier slot's record"
                : set ? "the descriptor's" : "the character's defaults", own);
    }
}

/**
 * Round N9 (SESSION.md section 24): at the barrier, the parts each rider wears (cRider::collectWornParts, from the bolt
 * database the load cut: func_0014C7A0) against its record's shown bolts (the look's "shown" line: the load's refresh
 * must not have changed them): "whole" when every shown bolt is worn. The race's logs compare ("worn" lines).
 */
void LogWorn(struct cGame* game)
{
    if (PcCtmWorldOn() && PcCtmCoop())
        PcHeapBaseHash("barrier");      // round LODGE1
    for (int i = 0; i < game->AI->NumberOfRidersAllocated && i < kPcRaceSlots; i++) {
        cRider* r = game->AI->Riders[i];
        if (!r)
            continue;
        const int p = cBELibrary_getProfileIndex(r->mAIIndex), c = cBELibrary_getCharacterID(r->mAIIndex);
        if (p < 0 || p > 2 || c < 0 || c >= 10)
            continue;
        tBEBoltDef* list[400];          // cBEBoltDB's kMaxModelBolts: a character's every bolt
        const int worn = r->collectWornParts(list);
        unsigned int h = 2166136261u;
        for (int k = 0; k < worn; k++)
            h = (h ^ (unsigned int)(list[k]->id + 1)) * 16777619u;
        int shown = 0;
        const unsigned int shownHash = PcHubLookShown(&cBELibrary_profileLib[p][c], &shown);
        HostLog("race", "worn: rider %d (%s, profile %d): %d parts (%08x); shown %08x of %d: %s", i,
                PcHubCharacterName(c), p, worn, h, shownHash, shown, worn == shown ? "whole" : "NOT WHOLE");
    }
}

/**
 * Round N3F: at the barrier, before the race's first tick: with stats_max every rider's row of the working table is
 * its character's maximum again (the load wrote the computers' rows: cComputer::setAttributeLevels, the peak's level
 * 1, 4 or 7) and no rider keeps a forced attribute level (cRider::mStatsIndex, which the attribute getters take over
 * the table when positive: the 2003 ranked game's 8, a custom rule's 1). Logs each rider's levels (the machines'
 * logs compare).
 */
void ApplyStats(struct cGame* game, const char* when)
{
    char line[512];
    int n = 0;
    for (int i = 0; i < game->AI->NumberOfRidersAllocated && i < kPcRaceSlots; i++) {
        cRider* r = game->AI->Riders[i];
        if (!r)
            continue;
        int p = cBELibrary_getProfileIndex(r->mAIIndex), c = cBELibrary_getCharacterID(r->mAIIndex);
        tBEStatDB& v = cBEStatInterface_currentStat[p][c];
        const tBEStatDefault& m = cBELibrary_statDefault[c];
        if (s.desc.statsMax) {
            r->mStatsIndex = 0;
            SetMaxStats(v, c);
        }
        n += snprintf(line + n, sizeof line - (size_t)n, "%s r%d c%d i%d %d/%d %d/%d %d/%d %d/%d %d/%d %d/%d %d/%d",
                      n ? ";" : "", i, c, r->mStatsIndex, v.cSpeed / 5, m.cMaxSpeed, v.cAccel / 5, m.cMaxAccel,
                      v.cTrick / 5, m.cMaxTrick, v.cEdging / 5, m.cMaxEdging, v.cSpin / 5, m.cMaxSpin,
                      v.cToughness / 5, m.cMaxToughness, v.cStability / 5, m.cMaxStability);
        if (n >= (int)sizeof line)
            n = (int)sizeof line - 1;
    }
    HostLog("race", "stats %s (%s): level / maximum (speed accel trick edging spin toughness stability):%s",
            s.desc.statsMax ? "max" : "the profiles'", when, line);
}

/**
 * Round N7: each rider's points (the HUD's score: its metrix's TotalPoints, from its start points), its boost meter
 * (BoostPowerBar, 0 to 1) and start handicap (seconds) at @p when, simulation state the machines' logs compare: at the
 * countdown every rider's are 0 (no bragging rights online; before N7 humans 2-5 read theirs past the table).
 */
void LogPoints(const struct cGame* game, const char* when)
{
    char line[512];
    int n = 0;
    for (int i = 0; i < game->AI->NumberOfRidersAllocated && i < kPcRaceSlots && n < (int)sizeof line - 40; i++) {
        const cRider* r = game->AI->Riders[i];
        if (!r)
            continue;
        const cRiderMetrix* m = r->mMetrix;
        n += snprintf(line + n, sizeof line - (size_t)n, "%s r%d %d / %.2f / %d", n ? ";" : "", i,
                      m ? m->Totals.TotalPoints : -1, r->BoostPowerBar, r->mStartHandicap);
    }
    if (n >= (int)sizeof line)
        n = (int)sizeof line - 1;
    HostLog("race", "points / boost / start handicap (%s):%s", when, line);
}

/**
 * Round N11: each human's replay cache at the race's end: its command runs (RecordCursor) of the buffer's 0x1000, and
 * the replay's ReplayError (a full cache sets it: the replay stops recording key frames there, as on the PS2).
 */
void LogReplayCaches(const struct cGame* game)
{
    char line[256];
    int n = 0;
    const cAI* ai = game->AI;
    for (int i = 0; i < ai->NumberOfPlayersAllocated && i < kHumans && n < (int)sizeof line - 24; i++) {
        const cPlayer* pl = ai->Players[i];
        const cReplayCache* c = pl ? pl->ReplayCache : 0;
        n += snprintf(line + n, sizeof line - (size_t)n, " P%d %d", i + 1, c ? c->RecordCursor : -1);
    }
    if (n >= (int)sizeof line)
        n = (int)sizeof line - 1;
    const cReplay* replay = game->Replay;
    HostLog("race", "replay caches (command runs of 4096):%s; replay error %d, recorded to tick %d", line,
            replay ? replay->ReplayError : -1, replay ? replay->EndRecordTick : -1);
}

void (*sFrameHook)(struct cGame* game);     // PcRaceSetFrameHook
void LeaveToMenus(struct cGame* game, const char* why);
void KeepResults(const cGame* game);
void LeaveAsk(const char* why);
int LeaveAsked(struct cGame* game);
int CoopEvent();
int sManual;                                // PcRaceManualStart: SSX3_RACE's races wait for PcRaceStart
int sRaceNext;                      // the index of the next file in the list

// ---- the descriptor's text form -----------------------------------------------------------------------------------

/** Appends to @p buf at @p n (as snprintf, bounded). */
int Add(char* buf, int size, int n, const char* fmt, ...) __attribute__((format(printf, 4, 5)));
int Add(char* buf, int size, int n, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int k = vsnprintf(buf + (n < size ? n : size), n < size ? size - n : 0, fmt, ap);
    va_end(ap);
    return n + (k > 0 ? k : 0);
}

/** Reads a whole file into a NUL-terminated malloc'd buffer, or 0. */
char* ReadFile(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* buf = (char*)malloc(n + 1);
    if (buf && fread(buf, 1, n, f) != (size_t)n) {
        free(buf);
        buf = 0;
    }
    if (buf)
        buf[n] = 0;
    fclose(f);
    return buf;
}

/** Round GS1b: whether descriptor text @p text has a line of key @p key (the key, then a space or a tab). */
bool HasKey(const char* text, const char* key)
{
    const size_t k = strlen(key);
    for (const char* p = text; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : 0)
        if (!strncmp(p, key, k) && (p[k] == ' ' || p[k] == '\t'))
            return true;
    return false;
}

/** The events round DR2's finish clock is for, by the descriptor's mode: a Race (0) and a Marathon Race (5); the
 *  others have a clock of their own from GO. */
bool FinishClockEvent(int mode)
{
    return mode == 0 || mode == 5;
}

// ---- the input files------------------------------------------------------------------------------------------------

/** Appends (tick, sample) to @p t. */
void TrackAdd(FileTrack* t, int tick, const PcPadSample* smp)
{
    if (t->n == t->cap) {
        t->cap = t->cap ? t->cap * 2 : 1024;
        t->tick = (int*)realloc(t->tick, t->cap * sizeof *t->tick);
        t->s = (PcPadSample*)realloc(t->s, t->cap * sizeof *t->s);
    }
    t->tick[t->n] = tick;
    t->s[t->n++] = *smp;
}

/** The sample of track @p t at @p tick (the newest entry at or before it; zeros before the first). */
PcPadSample TrackAt(const FileTrack* t, int tick)
{
    PcPadSample z;
    memset(&z, 0, sizeof z);
    int lo = 0, hi = t->n - 1, at = -1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (t->tick[mid] <= tick) {
            at = mid;
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return at < 0 ? z : t->s[at];
}

/**
 * Loads an input file (the input log's format: `TICK SLOT [VALUE=X ...]` lines, each the values that changed from the
 * slot's previous line; `#` comments) into the tracks of the slots @p want (a bit per slot).
 */
int LoadInputFile(const char* path, unsigned int want)
{
    char* text = ReadFile(path);
    if (!text) {
        HostLog("race", "cannot read the input file %s", path);
        return 0;
    }
    PcPadSample cur[kPcRaceSlots];
    memset(cur, 0, sizeof cur);
    int lines = 0;
    for (char* line = strtok(text, "\n"); line; line = strtok(0, "\n")) {
        if (line[0] == '#')
            continue;
        int tick, slot, used;
        if (sscanf(line, "%d %d%n", &tick, &slot, &used) != 2 || slot < 0 || slot >= kPcRaceSlots)
            continue;
        for (char* p = line + used;;) {
            int k, m;
            float v;
            if (sscanf(p, " %d=%f%n", &k, &v, &m) != 2)
                break;
            if (k >= 0 && k < kPcPadValues)
                cur[slot].v[k] = v;
            p += m;
        }
        if (want & (1u << slot)) {
            TrackAdd(&s.file[slot], tick, &cur[slot]);
            lines++;
        }
    }
    free(text);
    HostLog("race", "input file %s: %d samples", path, lines);
    return 1;
}

/** The input log: slot @p slot's sample of tick @p tick, as the values that changed. */
void LogSample(int tick, int slot, const PcPadSample* smp)
{
    char line[kPcPadValues * 24 + 32];
    int n = snprintf(line, sizeof line, "%d %d", tick, slot);
    for (int k = 0; k < kPcPadValues; k++)
        if (memcmp(&smp->v[k], &s.logged[slot].v[k], sizeof smp->v[k]))
            n = Add(line, sizeof line, n, " %d=%.9g", k, smp->v[k]);
    s.logged[slot] = *smp;
    fprintf(s.log, "%s\n", line);
}

// ---- the race's flow ------------------------------------------------------------------------------------------------

/** Starts the next race of the SSX3_RACE list: 1 when there was one. */
int RequestNextFromList()
{
    const char* p = sRaceList;
    for (int i = 0; i < sRaceNext && p; i++) {
        p = strchr(p, ',');
        p = p ? p + 1 : 0;
    }
    if (!p || !*p)
        return 0;
    char path[512];
    int len = (int)strcspn(p, ",");
    snprintf(path, sizeof path, "%.*s", len, p);
    sRaceNext++;
    char* text = ReadFile(path);
    if (!text)
        HostFatal("race", "SSX3_RACE: cannot read %s", path);
    PcRaceDesc d;
    char err[160];
    int ok = PcRaceParse(text, &d, err, sizeof err);
    const bool sitKey = HasKey(text, "sit_start"), leaversKey = HasKey(text, "leavers"),
               loopsKey = HasKey(text, "reset_loops"), clockKey = HasKey(text, "finish_clock");
    free(text);
    if (!ok)
        HostFatal("race", "SSX3_RACE: %s: %s", path, err);
    if (PcRaceDropInEnv())
        d.dropIn = PcRaceDropInEnv();   // round HB: SSX3_NET_DROPIN=1 (2: round HB4; 3: round DT; a race server's
                                        // descriptor carries it: netgame.cpp)
    if (!sitKey)
        d.sitStart = PcRaceSitStartEnv();   // round GS1b: as the race server's text has it (netgame.cpp
                                            // ReadDescriptor; none for a kept log's re-run: the log decides)
    if (!leaversKey)
        d.leavers = PcRaceLeaversEnv() && !d.fr.on && !d.ctm.on;    // round DR1: the same way
    if (!loopsKey)
        d.resetLoops = PcRaceResetLoopsEnv() && d.track.on;         // round DR1
    if (!clockKey && FinishClockEvent(d.gameMode) && !d.fr.on && !d.ctm.on)
        PcRaceFinishClockEnv(d.finishClock);                        // round DR2
    char why[240], kept[300];
    if (!PcNetTrackReady(&d.track, why, sizeof why)) {  // round TN: before any load, with the reason (a server's:
        // the hub passes it on; PcRaceLoad would only refuse). Round RH1: a race server's re-run of a kept log
        // (SSX3_NET_REPLAY) takes a conversion that re-runs the log's races identically (its manifest's "replays")
        const char* replay = getenv("SSX3_NET_REPLAY");
        if (!replay || !*replay || !PcNetTrackReplayKept(&d.track, kept, (int)sizeof kept))
            HostFatal("race", "SSX3_RACE: %s: %s", path, why);
        HostLog("race", "SSX3_RACE: %s", kept);
    }
    const char* slot = getenv("SSX3_RACE_SLOT");
    int local = slot ? atoi(slot) : 0;
    if (getenv("SSX3_DEDICATED"))
        local = -1;
    if (!PcRaceLoad(&d, local))
        HostFatal("race", "SSX3_RACE: %s: not accepted", path);
    s.autoStart = !sManual;
    HostLog("race", "SSX3_RACE: %s, local slot %d", path, local);
    return 1;
}

/**
 * SSX3_RACE_ABORT=T[,T2...] (a test fault): race k of the process (1 = the first) is abandoned after race tick T_k, as
 * PcRaceAbort does; SSX3_RACE's list then goes on with its next race. 0 or a missing entry: that race runs on.
 */
int AbortDue(int race, int tick)
{
    static const char* const list = getenv("SSX3_RACE_ABORT");
    const char* p = list;
    for (int i = 1; p && *p && i < race; i++) {
        p = strchr(p, ',');
        p = p ? p + 1 : 0;
    }
    if (!p || !*p)
        return 0;
    int at = atoi(p);
    return at > 0 && tick >= at;
}

/**
 * The boot's profiles, copied once: at the first save's load (hook race_save_load, round N6), else at the first front
 * end's start (hook race_boot, cSSXApp::startFELoad, round H2), else at the debug front end's first frame. The boot's
 * autoload (a memory card with a save) loads the options and the first profile before the first front end's start:
 * round N6's desync at race tick 240 (docs/online/SESSION.md section 21) was a career's profile copied as the boot's,
 * its character records ridden by an AI rider on one machine only. Copied before any load, every machine holds the
 * game's own defaults, with or without a save; the log line's hashes show it (PcRaceTablesHash: without the records'
 * pointers, so machines compare).
 */
int sBootPinned;                            // 1: PinBootProfiles has copied them
unsigned int sTablesHash;                   // round N6: PcRaceTablesHash's value, from the copy

void PinBootProfiles(const char* where)
{
    if (sBootPinned)
        return;
    sBootPinned = 1;
    memcpy(Table(&sBootProfiles), cBELibrary_profileLib, kProfileBytes);
    sBootRules = cBERules_mRules;
    unsigned int h = 2166136261u, hr = 2166136261u;
    for (unsigned int i = 0; i < kProfileBytes; i++)
        h = (h ^ sBootProfiles[i]) * 16777619u;
    for (unsigned int i = 0; i < sizeof sBootRules; i++)
        hr = (hr ^ ((const unsigned char*)&sBootRules)[i]) * 16777619u;
    // round N6: the machines' hash: each record less its bolt map's pointer (a host address), then the rules
    const unsigned int skip = offsetof(cBECharProfileDB, mpBoltsMap), rec = sizeof(cBECharProfileDB);
    unsigned int t = 2166136261u;
    for (unsigned int i = 0; i < kProfileBytes; i++)
        if (i % rec < skip || i % rec >= skip + sizeof(void*))
            t = (t ^ sBootProfiles[i]) * 16777619u;
    for (unsigned int i = 0; i < sizeof sBootRules; i++)
        t = (t ^ ((const unsigned char*)&sBootRules)[i]) * 16777619u;
    sTablesHash = t;
    int own = 0;
    for (int c = 0; c < 10; c++) {
        const tBEStatDB& o = cBELibrary_profileLib[0][c].statDB;
        own += o.cSpeed + o.cAccel + o.cTrick + o.cEdging + o.cSpin + o.cToughness + o.cStability;
    }
    HostLog("race", "the boot's profiles and rules copied at %s (fnv %08x, rules %08x; the race tables %08x, "
            "profile 0's points %d)", where, h, hr, t, own);
    // round N6's test knob: SSX3_NET_TABLES_DUMP=FILE writes profile 0's ten records as copied, the fixture a test save
    // is made from (tools/online/save_fixture.py; hub_check.sh --save fixture)
    const char* dump = getenv("SSX3_NET_TABLES_DUMP");
    FILE* f = dump && *dump ? fopen(dump, "wb") : NULL;
    if (f) {
        const size_t n = 10 * sizeof(cBECharProfileDB);
        HostLog("race", "the boot's profile 0 written to %s (%s)", dump,
                fwrite(sBootProfiles, 1, n, f) == n && fclose(f) == 0 ? "ok" : (fclose(f), "failed"));
    }
    PcCtmBootJob(sBootProfiles);            // round K4: SSX3_CTM_NEW_CAREER, the hub's new career (pc/ctm; exits)
    PcCtmShopJob(sBootProfiles);            // round K6: SSX3_CTM_SHOP, the hub's shop job (pc/ctm/shop.cpp; exits)
}

} // namespace
extern "C" void PcNetServerStandby(void);   // pc/net/netgame.cpp
namespace {

/** Reads SSX3_RACE once, at the first front-end frame. */
void BootOnce()
{
    static int done;
    if (done)
        return;
    done = 1;
    PinBootProfiles("the debug front end's first frame");
    PcNetServerStandby();                   // round COFLOW: a server started ahead waits here for its race
    const char* list = getenv("SSX3_RACE");
    if (!list || !*list)
        return;
    snprintf(sRaceList, sizeof sRaceList, "%s", list);
    RequestNextFromList();
}

/**
 * True while the game flow is the race (pre-race to the finish line; round HB: a drop-in race's track start after its
 * barrier too, pc/net/dropin.cpp) and live: the replay records, or is in its
 * pre-race or ended states (cGFFinishlineState::gainFocus ends the recording; the riders still ride), not a playback.
 */
bool InRace(const cGame* game)
{
    int flow = game->mCurrentStateID;
    int replay = game->Replay ? game->Replay->State : kGameRecording;
    return ((flow >= kGFSM_EventStart && flow <= kGFSM_Finishline) || (flow == kGFSM_TrackStart && s.dropIn))
           && (replay == kGameRecording || (replay >= kPreRace && replay <= kReplayEnd));
}

/**
 * The pre-race's game flow, whose ticks ride neutral pads: before the countdown (kGFSM_EventStart, kGFSM_PreEvent);
 * round HB: in a drop-in race also the helicopter's drop (kGFSM_TrackStart, after the barrier) and the gate's last
 * ticks, until the riders drop in at the gate's opening (pc/net/dropin.cpp). Round HB4: in a drop-in heat every tick
 * before its GO (the barrier's release + kPcDropInCountdown), whatever the flow: a Marathon run has no gate (game
 * modes 5 and 6 go from the pre-event straight to riding, a tick before the GO); a Race's gate opens at the GO.
 * @param tick the race tick about to run
 */
bool PreRaceFlow(const cGame* game, int tick)
{
    const int flow = game->mCurrentStateID;
    return flow < kGFSM_Gate
           || (s.dropIn && (flow == kGFSM_TrackStart || flow == kGFSM_Gate || tick < s.heatBase + kPcDropInCountdown));
}

/**
 * The race tick of the tick about to run on @p ai (the offset follows the AI tick's reset at the countdown, if it
 * comes after the release; a re-simulation's earlier AI tick is a rollback, not that reset).
 */
int TickOf(const cAI* ai)
{
    if (ai->AITick < s.lastAITick && !s.resetSeen && !PcRollbackResimulating()) {   // a rollback is no reset
        s.offsetPre = s.offset;
        s.offset = s.curTick + 1 - ai->AITick;
        s.resetTick = s.curTick + 1;
        s.resetSeen = 1;
    }
    s.lastAITick = ai->AITick;
    return ai->AITick + s.offset;
}

/** Slot @p slot's sample of tick @p tick in the timeline, or 0. */
Tagged* At(int slot, int tick)
{
    Tagged* t = sRings ? &sRings->in[slot][tick & (kRing - 1)] : 0;
    return t && t->tick == tick ? t : 0;
}

/** Slot @p slot's sample for tick @p tick: its own, else the file's, else the newest earlier one (the prediction). */
PcPadSample SampleFor(int slot, int tick)
{
    Tagged* t = At(slot, tick);
    if (t)
        return t->s;
    if (s.file[slot].n)
        return TrackAt(&s.file[slot], tick);
    for (int back = 1; back < kRing; back++) {
        t = At(slot, tick - back);
        if (t)
            return t->s;
    }
    PcPadSample z;
    memset(&z, 0, sizeof z);
    return z;
}

/** qsort's order of two unsigned ints. */
int CompareU32(const void* a, const void* b)
{
    unsigned int x = *(const unsigned int*)a, y = *(const unsigned int*)b;
    return x < y ? -1 : x > y;
}

/**
 * The cost line: the simulation's time per tick (cGame::update's entry to the tick's end), mean, p99 and max, and
 * (round DP) the ticks of 8 ms or more and of a whole vblank period or more.
 */
void LogCost()
{
    if (!s.nTicks)
        return;
    if (s.costBounded) {            // round K2: from the histogram (10 us buckets)
        unsigned int p50 = 0, p99 = 0;
        long long seen = 0;
        for (int b = 0; b < kCostBuckets; b++) {
            const long long was = seen;
            seen += s.costHist[b];
            if (was <= s.nTicks / 2 && seen > s.nTicks / 2)
                p50 = (unsigned int)b * kCostBucketNs + kCostBucketNs / 2;
            if (was <= (long long)s.nTicks * 99 / 100 && seen > (long long)s.nTicks * 99 / 100)
                p99 = (unsigned int)b * kCostBucketNs + kCostBucketNs / 2;
        }
        HostLog("race", "cost: %d ticks, the update %.3f ms mean, p50 %.3f, p99 %.3f, max %.3f (10 us buckets); %llu "
                "frames held at the barrier, %llu drawn while the session waited; %d ticks of 8 ms or more, %d of a "
                "vblank period or more", s.nTicks, s.costSum / 1e6 / s.nTicks, p50 / 1e6, p99 / 1e6, s.costMax / 1e6,
                s.heldFrames, s.skippedFrames, s.costSlow, s.costOver);
        return;
    }
    unsigned int* v = (unsigned int*)malloc(s.nTicks * sizeof *v);
    memcpy(v, s.tickNs, s.nTicks * sizeof *v);
    qsort(v, s.nTicks, sizeof *v, CompareU32);
    unsigned long long sum = 0;
    int slow = 0, overPeriod = 0;
    for (int i = 0; i < s.nTicks; i++) {
        sum += v[i];
        slow += v[i] >= (unsigned int)kSlowTickNs;
        overPeriod += v[i] >= (unsigned int)kPeriodNs;
    }
    HostLog("race", "cost: %d ticks, the update %.3f ms mean, p50 %.3f, p99 %.3f, max %.3f; %llu frames held at the "
            "barrier, %llu drawn while the session waited; %d ticks of 8 ms or more, %d of a vblank period or more",
            s.nTicks, sum / 1e6 / s.nTicks, v[s.nTicks / 2] / 1e6, v[s.nTicks * 99 / 100] / 1e6, v[s.nTicks - 1] / 1e6,
            s.heldFrames, s.skippedFrames, slow, overPeriod);
    free(v);
}

/**
 * The script master table's play counts back to zero, as a fresh process has them. The game casts a category's
 * pre-race and in-race scripts from its least-played ones (cSSXScriptEngine::GetScriptFromCategory) and counts every
 * play (OnStartScript) for the life of the process, so without this the second load in a process picked the other of
 * two pre-race scripts, posed the riders differently and differed from the first tick on (RACE.md section 3).
 */
void ResetScriptPlays()
{
    if (!ScriptEngine || !ScriptEngine->mpMasterTableHeader || !ScriptEngine->mpMasterTable)
        return;
    int n = ScriptEngine->mpMasterTableHeader->numScripts, played = 0;
    for (int i = 0; i < n; i++) {
        played += ScriptEngine->mpMasterTable[i].numTimesPlayed != 0;
        ScriptEngine->mpMasterTable[i].numTimesPlayed = 0;
    }
    if (played)
        HostLog("race", "the play counts of %d scripts reset", played);
}

/**
 * SSX3_RACE_BX_SCRAMBLE=1 (a test, round N1F): BXrandom gets a seed from the clock at the race's seeding, at every
 * frame's entry and at every tick's input, so every presentation draw differs from any other run's. The state hash
 * (all groups but rand.bx) must still equal an unscrambled run's: nothing the simulation reads comes from BXrand.
 */
void ScrambleBx()
{
    if (!sCast.scramble || sCast.depth)
        return;
    sCast.scrambles++;
    BXsrand((unsigned int)HostMonotonicNs() ^ (sCast.scrambles * 0x9E3779B9u));
}

#ifdef SSX3_DEDICATED
/**
 * The server target (host_build.py --target server): headless defaults before anything reads them: null graphics,
 * audio and movies, no window; SSX3_DEDICATED marks the process (no local human, exit at the race's end).
 */
__attribute__((constructor)) void ServerDefaults()
{
    static const char* const kDefaults[][2] = {{"SSX3_GFX", "null"}, {"SSX3_AUDIO", "null"}, {"SSX3_MOVIES", "0"},
                                               {"SSX3_INTRO_MOVIES", "0"}, {"SSX3_HIDDEN", "1"},
                                               {"SSX3_DEDICATED", "1"}};
    for (unsigned int i = 0; i < sizeof kDefaults / sizeof kDefaults[0]; i++)
        setenv(kDefaults[i][0], kDefaults[i][1], 0);
    if (!getenv("SSX3_RACE")) {
        fprintf(stderr, "ssx3_server: SSX3_RACE=descriptor[,descriptor...] is required\n");
        exit(2);
    }
}
#endif

} // namespace

// ---- the descriptor -------------------------------------------------------------------------------------------------

extern "C" int PcRaceDescribe(PcRaceDesc* d)
{
    memset(d, 0, sizeof *d);
    const cBERaceDB& r = cBENewRaceInterface_newRace;      // what the load reads (cAI::InitPlayers ...)
    d->version = kPcRaceDescVersion;
    d->location = r.iLocationIdx;
    d->gamePath = r.cGamePath;
    d->gameMode = r.cGameMode;
    d->gameEvent = r.cGameEvent;
    d->difficulty = r.cDifficultyLevel;
    d->raceTime = r.iRaceTime;
    d->bamLocation = cBENewRaceInterface_bIsBamLocation;
    d->humans = r.iNumberHumans;
    d->mission = r.iNumberMissionRiders;
    d->ai = r.iNumberAI;
    d->riders = r.iNumberRiders;
    for (int i = 0; i < kPcRaceSlots; i++) {
        d->playerGate[i] = r.playerID[i];
        d->gatePlayer[i] = r.riderID[i];
        const cBEPlayerDB& p = cBENewPlayerInterface_tempPlayers[i];    // getRiderCtrlID / getRiderCharID
        PcRaceSlot& o = d->slot[i];
        o.controller = p.iControllerID;
        o.character = p.cCharacterID;
        o.cheatCharacter = p.cCheatCharacterID;
        o.controlMap = p.cControlMap;
        o.flags = ((const unsigned char*)&p)[0x10];
        o.camera = p.iCamera;
        o.aux = p.unk_018;
        memcpy(o.name, p.strUserName, sizeof o.name);
    }
    d->seed = 1;
    d->intro = 1;
    d->riderStreams = 1;
    d->statsMax = 1;
    return 1;
}

extern "C" int PcRaceFormat(const PcRaceDesc* d, char* buf, int size)
{
    int n = 0;
    n = Add(buf, size, n, "# SSX 3 race descriptor (pc/net/race.cpp; docs/online/RACE.md)\nssx3race %d\n", d->version);
    n = Add(buf, size, n, "location %d\npath %d\nmode %d\nevent %d\ndifficulty %d\nrace_time %d\nbam %d\n", d->location,
            d->gamePath, d->gameMode, d->gameEvent, d->difficulty, d->raceTime, d->bamLocation);
    n = Add(buf, size, n, "humans %d\nmission %d\nai %d\nriders %d\n", d->humans, d->mission, d->ai, d->riders);
    n = Add(buf, size, n, "gates");
    for (int i = 0; i < kPcRaceSlots; i++)
        n = Add(buf, size, n, " %d", d->playerGate[i]);
    n = Add(buf, size, n, "\nplayers");
    for (int i = 0; i < kPcRaceSlots; i++)
        n = Add(buf, size, n, " %d", d->gatePlayer[i]);
    n = Add(buf, size, n, "\nseed 0x%08x\nintro %d\nrider_streams %d\nstats_max %d\n", d->seed, d->intro,
            d->riderStreams, d->statsMax);
    if (d->dropIn)      // round HB (fork issue #82): only when on (older builds refuse it; 2: round HB4's, 3: round
                        // DT's; 0.8.2 refuses 2, 0.9.1 refuses 3)
        n = Add(buf, size, n, "dropin %d\n", d->dropIn);
    if (d->minHumans)   // round R2: a ranked match's (older builds refuse it)
        n = Add(buf, size, n, "min_humans %d\n", d->minHumans);
    if (d->sitStart)    // round GS1b: the sit-down start (older builds refuse it; 2: round GS1c's, 0.9.10 refuses it)
        n = Add(buf, size, n, "sit_start %d\n", d->sitStart);
    if (d->leavers)     // round DR1: the event doesn't wait for a player who left (older builds refuse it)
        n = Add(buf, size, n, "leavers %d\n", d->leavers);
    if (d->resetLoops)  // round DR1: an imported course's reset that leads back to itself (older builds refuse it)
        n = Add(buf, size, n, "reset_loops %d\n", d->resetLoops);
    if (d->finishClock[0])  // round DR2: the riders still out have a clock once one is home (older builds refuse it)
        n = Add(buf, size, n, "finish_clock %d %d %d %d %d %d\n", d->finishClock[0], d->finishClock[1],
                d->finishClock[2], d->finishClock[3], d->finishClock[4], d->finishClock[5]);
    for (int i = 0; i < kPcRaceSlots; i++) {
        const PcRaceSlot& o = d->slot[i];
        n = Add(buf, size, n, "slot %d ctrl %d char %d cheat %d map %d flags 0x%02x camera %d aux %d name ", i,
                o.controller, o.character, o.cheatCharacter, o.controlMap, o.flags & 0xFF, o.camera, o.aux);
        for (int k = 0; k < (int)sizeof o.name; k++)
            n = Add(buf, size, n, "%02x", (unsigned char)o.name[k]);
        n = Add(buf, size, n, "\n");
    }
    for (int i = 0; i < kPcRaceSlots; i++) {     // round N8: the looks (the bolt ids)
        if (!d->look[i][0])
            continue;
        n = Add(buf, size, n, "look %d", i);
        for (int k = 0; k < kPcRaceLookItems && d->look[i][k]; k++)
            n = Add(buf, size, n, " %u", d->look[i][k] - 1u);
        n = Add(buf, size, n, "\n");
    }
    for (int i = 0; i < kPcRaceSlots; i++)       // round DS: the humans' uber tricks
        if (d->ubers[i][0])
            n = Add(buf, size, n, "ubers %d %d %d %d %d %d %d\n", i, d->ubers[i][0], d->ubers[i][1], d->ubers[i][2],
                    d->ubers[i][3], d->ubers[i][4], d->ubers[i][5]);
    if (d->format)
        n = Add(buf, size, n, "format %s\n", PcNetFormatName(d->format));     // round OM1a
    n = PcNetMatchFormat(&d->match, buf, size, n);       // round OL1a: heats, contact, the host
    if (!d->fr.on && d->fr.end > 0)
        n = Add(buf, size, n, "end %d\n", d->fr.end);      // round OL1a: the host's end (a test stand-in) in any event
    n = PcNetTrackFormat(&d->track, buf, size, n);       // round TN: the imported track
    n = PcCtmFormat(&d->ctm, buf, size, n);              // round K1: a career segment (written only when on)
    return PcNetFreeRideFormat(&d->fr, buf, size, n);    // round OF1
}

extern "C" int PcRaceUberGrab(int g)
{
    return g >= 0 && g < kPcRaceUberGrabs ? kUberGrab[g] : -1;
}

extern "C" int PcRaceOwnUbers(int character, unsigned char out[kPcRaceUberGrabs])
{
    memset(out, 0, kPcRaceUberGrabs);
    if (character < 0 || character >= 10)
        return 0;
    // the player's own: the live records outside a descriptor race, the copy kept from its load while one runs
    const unsigned char* rec = (sProfilesPinned ? sOwnTricks : cBEBAGTInterface_stagedTricks)
                               + character * kTrickRecordBytes;
    for (int g = 0; g < kPcRaceUberGrabs; g++) {
        const int v = rec[kUberGrab[g] * 6 + 1];
        if (!UberOk(g, v)) {
            memset(out, 0, kPcRaceUberGrabs);
            return 0;
        }
        out[g] = (unsigned char)v;
    }
    return 1;
}

/**
 * Round K1 (pc/ctm/ctm.cpp, S14): the player's own tables as kept at a descriptor race's submit, for the save the card
 * gets while a career segment runs: the three profiles (cBELibrary_profileLib's bytes), the six player records and the
 * top-5 tables (each the live one when none is kept).
 * @return 1 while the race's profiles are pinned (the copies exist), else 0
 */
extern "C" int PcRaceOwnTables(const unsigned char** profiles, const unsigned char** players,
                               const unsigned char** highScores)
{
    if (!sProfilesPinned)
        return 0;
    *profiles = Table(&sOwnProfiles);
    *players = sPlayersKept ? sOwnPlayers : (const unsigned char*)cBELibrary_playerDB;
    *highScores = sHighScoresKept ? sOwnHighScores : (const unsigned char*)cBELibrary_highScores;
    return 1;
}

namespace {

/**
 * Round N3J: a "name" line's name (the rest of the line, its outer spaces dropped) into @p out, at most @p size - 1
 * characters: printable ASCII (the game's fonts), anything else read as '?'. @return 1 with a name, 0 for none
 */
int ParseName(const char* a, char* out, int size)
{
    while (*a == ' ' || *a == '\t')
        a++;
    int n = 0;
    for (; *a && *a != '\n' && *a != '\r' && n < size - 1; a++)
        out[n++] = *a >= 32 && *a < 127 ? *a : '?';
    while (n > 0 && (out[n - 1] == ' ' || out[n - 1] == '\t'))
        n--;
    out[n] = 0;
    return n > 0;
}

/**
 * Round N8: a "look" line, "<slot> <id> <id> ..." (the bolt ids, at most kPcRaceLookItems, each below 65535), into
 * d->look[slot] as id + 1. @return 1 when well-formed
 */
int ParseLook(const char* a, PcRaceDesc* d)
{
    int i, m = 0;
    if (sscanf(a, "%d%n", &i, &m) != 1 || i < 0 || i >= kPcRaceSlots)
        return 0;
    unsigned short* look = d->look[i];
    memset(look, 0, sizeof d->look[i]);
    int n = 0;
    for (const char* p = a + m;;) {
        while (*p == ' ' || *p == '\t')
            p++;
        if (!*p || *p == '\n' || *p == '\r')
            break;
        unsigned int id;
        int used = 0;
        if (n == kPcRaceLookItems || sscanf(p, "%u%n", &id, &used) != 1 || used <= 0 || id >= 65535u)
            return 0;
        look[n++] = (unsigned short)(id + 1);
        p += used;
    }
    return 1;
}

} // namespace

extern "C" int PcRaceParse(const char* text, PcRaceDesc* d, char* err, int errSize)
{
    char dummy[8];
    if (!err) {
        err = dummy;
        errSize = sizeof dummy;
    }
    memset(d, 0, sizeof *d);
    d->intro = 1;
    d->riderStreams = 1;
    d->statsMax = 1;                    // round N3F: a descriptor without the key (older files) gets the default
    PcNetMatchDescInit(&d->match);      // round OL1a: no match lines
    int line = 0, seen = 0;
    char slotNames[kPcRaceSlots][sizeof d->slot[0].name + 1] = {};   // round N3J: "name" lines, after the slots
    for (const char* p = text; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : 0) {
        line++;
        char key[32];
        int used = 0;
        if (*p == '#' || *p == '\n' || *p == '\r' || sscanf(p, "%31s%n", key, &used) != 1)
            continue;
        const char* a = p + used;
        int ok = 1;
        unsigned int u;
        int* const ints[] = {&d->version, &d->location, &d->gamePath, &d->gameMode, &d->gameEvent, &d->difficulty,
                             &d->raceTime, &d->bamLocation, &d->humans, &d->mission, &d->ai, &d->riders, &d->intro,
                             &d->riderStreams, &d->statsMax, &d->dropIn, &d->sitStart, &d->leavers,
                             &d->resetLoops};
        const char* const names[] = {"ssx3race", "location", "path", "mode", "event", "difficulty", "race_time", "bam",
                                     "humans", "mission", "ai", "riders", "intro", "rider_streams", "stats_max",
                                     "dropin", "sit_start", "leavers", "reset_loops"};
        int k = 0;
        while (k < (int)(sizeof names / sizeof names[0]) && strcmp(key, names[k]))
            k++;
        if (k < (int)(sizeof names / sizeof names[0])) {
            ok = sscanf(a, "%d", ints[k]) == 1;
        } else if (!strcmp(key, "min_humans")) {
            ok = sscanf(a, "%d", &d->minHumans) == 1 && d->minHumans >= 1 && d->minHumans <= kPcRaceSlots;
        } else if (!strcmp(key, "finish_clock")) {      // round DR2
            int* c = d->finishClock;
            ok = sscanf(a, "%d %d %d %d %d %d", &c[0], &c[1], &c[2], &c[3], &c[4], &c[5]) == kPcFinishClockNumbers;
            for (int i = 0; i < kPcFinishClockNumbers; i++)
                ok = ok && c[i] >= 1 && c[i] <= 36000;
        } else if (!strcmp(key, "seed")) {
            ok = sscanf(a, "%i", (int*)&u) == 1;
            d->seed = u;
        } else if (!strcmp(key, "gates") || !strcmp(key, "players")) {
            int* v = key[0] == 'g' ? d->playerGate : d->gatePlayer;
            ok = sscanf(a, "%d %d %d %d %d %d", v, v + 1, v + 2, v + 3, v + 4, v + 5) == 6;
        } else if (!strcmp(key, "slot")) {
            int i, m;
            PcRaceSlot o;
            char name[32] = "";
            ok = sscanf(a, "%d ctrl %d char %d cheat %d map %d flags %i camera %d aux %d name %24s%n", &i,
                        &o.controller, &o.character, &o.cheatCharacter, &o.controlMap, &o.flags, &o.camera, &o.aux,
                        name, &m) == 9 && i >= 0 && i < kPcRaceSlots && strlen(name) == 2 * sizeof o.name;
            for (int c = 0; ok && c < (int)sizeof o.name; c++) {
                unsigned int byte;
                ok = sscanf(name + 2 * c, "%2x", &byte) == 1;
                o.name[c] = (char)byte;
            }
            if (ok)
                d->slot[i] = o;
        } else if (!strcmp(key, "name")) {
            int i, m = 0;
            ok = sscanf(a, "%d %n", &i, &m) == 1 && m > 0 && i >= 0 && i < kPcRaceSlots;
            if (ok)
                ok = ParseName(a + m, slotNames[i], (int)sizeof slotNames[i]);
        } else if (!strcmp(key, "look")) {
            ok = ParseLook(a, d);           // round N8
        } else if (!strcmp(key, "ubers")) {
            int i, v[kPcRaceUberGrabs];     // round DS: a human's uber tricks (second-tier variants)
            ok = sscanf(a, "%d %d %d %d %d %d %d", &i, v, v + 1, v + 2, v + 3, v + 4, v + 5) == 7 && i >= 0
                 && i < kPcRaceSlots;
            for (int g = 0; ok && g < kPcRaceUberGrabs; g++) {
                ok = UberOk(g, v[g]);
                d->ubers[i][g] = (unsigned char)v[g];
            }
        } else if (!strcmp(key, "format")) {
            ok = PcNetFormatParse(a, &d->format);   // round OM1a: showoff (jam: refused below until round OM1b)
        } else if (!strcmp(key, "track")) {
            ok = PcNetTrackParse(a, &d->track);     // round TN: the race's imported track (pc/net/track.cpp)
        } else if ((ok = PcNetMatchParseKey(key, a, &d->match)) >= 0) {
            // round OL1a: the match's keys (pc/net/match.cpp)
        } else if ((ok = PcNetFreeRideParseKey(key, a, &d->fr)) >= 0) {
            // round OF1: the free ride's keys (pc/net/freeride.cpp)
        } else if ((ok = PcCtmParseKey(key, a, &d->ctm)) >= 0) {
            // round K1: an online career segment's keys (pc/ctm/ctm.cpp)
        } else {
            snprintf(err, errSize, "line %d: unknown key \"%s\"", line, key);
            return 0;
        }
        if (!ok) {
            snprintf(err, errSize, "line %d: bad value for \"%s\"", line, key);
            return 0;
        }
        seen++;
    }
    for (int i = 0; i < kPcRaceSlots; i++)
        if (slotNames[i][0])
            memcpy(d->slot[i].name, slotNames[i], sizeof d->slot[i].name);    // 12 long: no NUL, as the game's
    if (d->version != kPcRaceDescVersion) {
        snprintf(err, errSize, "not a version %d descriptor (ssx3race %d)", kPcRaceDescVersion, d->version);
        return 0;
    }
    if (d->dropIn < 0 || d->dropIn > 3) {
        snprintf(err, errSize, "dropin %d (0-3)", d->dropIn);   // round HB; 2: round HB4; 3: round DT
        return 0;
    }
    if (d->sitStart < 0 || d->sitStart > kPcSitStartVersion) {
        snprintf(err, errSize, "sit_start %d (0-%d)", d->sitStart, kPcSitStartVersion);    // round GS1b; 2: GS1c
        return 0;
    }
    if (d->leavers < 0 || d->leavers > 1) {
        snprintf(err, errSize, "leavers %d (0 or 1)", d->leavers);     // round DR1
        return 0;
    }
    if (d->resetLoops < 0 || d->resetLoops > 1) {
        snprintf(err, errSize, "reset_loops %d (0 or 1)", d->resetLoops);      // round DR1
        return 0;
    }
    if (d->humans < 1 || d->humans > kHumans || d->riders > kPcRaceSlots || d->intro < 0 || d->intro > 1
        || d->statsMax < 0 || d->statsMax > 1) {
        snprintf(err, errSize, "humans %d (1-%d), riders %d (<= %d), intro %d (0 or 1), stats_max %d (0 or 1)",
                 d->humans, kHumans, d->riders, kPcRaceSlots, d->intro, d->statsMax);
        return 0;
    }
    if (d->minHumans > d->humans) {
        snprintf(err, errSize, "min_humans %d is more than humans %d", d->minHumans, d->humans);    // round R2
        return 0;
    }
    if (d->fr.on && (d->gameMode != kGAMEMODE_FREERIDE || d->ai || d->mission)) {
        snprintf(err, errSize, "freeride 1 needs mode %d and humans only (mode %d, ai %d, mission %d)",
                 kGAMEMODE_FREERIDE, d->gameMode, d->ai, d->mission);
        return 0;
    }
    if (d->ai < 0 || d->mission < 0 || d->humans + d->mission + d->ai != d->riders) {
        snprintf(err, errSize, "humans %d + mission %d + ai %d is not riders %d", d->humans, d->mission, d->ai,
                 d->riders);
        return 0;
    }
    if (!PcNetCourseCheck(d, err, errSize))     // round HL2: an online event only on its own courses
        return 0;
    if (!PcNetTrackCheck(d, err, errSize))      // round TN: location 22 with its imported track, in its world's event
        return 0;
    if (!PcNetMarathonCheck(d, err, errSize))   // round MR: a peak event on path 0: a Marathon run's rules
        return 0;
    if (!PcNetFormatCheck(d, err, errSize))     // round OM1a: the format's rules (Showoff: a 1v1 trick event)
        return 0;
    if (!PcNetMatchCheck(d, err, errSize))      // round OL1a: the match's rules
        return 0;
    if (!PcCtmCheck(d, err, errSize))           // round K1: a career segment's rules (pc/ctm/ctm.cpp)
        return 0;
    return seen > 0;
}

// ---- the API --------------------------------------------------------------------------------------------------------

/**
 * Abandons the running race (online N1C, the client's resync): the next frame goes back to the front end, where
 * PcRaceLoad can load the race again. Nothing happens without a running race.
 */
extern "C" void PcRaceCrashTest(const char* point, int tick)
{
    static const char* const want = getenv("SSX3_NET_SERVER_CRASH");
    if (!want || !*want || !getenv("SSX3_DEDICATED"))
        return;
    int hit = !strcmp(point, "tick") ? (want[0] >= '0' && want[0] <= '9' && tick >= atoi(want)) : !strcmp(want, point);
    if (!hit)
        return;
    HostLog("race", "SSX3_NET_SERVER_CRASH=%s: the server crashes now (%s, race tick %d)", want, point, tick);
    fflush(stderr);
    *(volatile int*)(size_t)8 = 0;  // the fault (a test): the crash handler's report, then the exit
}

extern "C" void PcRaceAbort(void)
{
    if ((s.phase == kRunning && !s.finished) || s.phase == kLoading || s.phase == kBarrier)
        s.abort = 1;            // round N10: the load's and the barrier's too (left at the barrier: race_hold)
}

/**
 * Round N3E (pc/net/pause.cpp): the player quits the running race (the online pause menu's Quit; the host's end, a
 * free ride's end): back to the menus, as the results' leave does. The online session has said its goodbye (a drop:
 * the server's bot rides on). Round CF: the race is over at once (no abort, no results), the leave itself (the
 * player's own tables and records back, cGame_exit) at the game frame's end (LeaveAsk).
 */
extern "C" void PcRaceLeave(const char* why)
{
    if (s.phase != kRunning || s.finished || s.leaving || !SSXApp || !SSXApp->Game)
        return;
    s.finished = 1;
    HostLog("race", "race %d left after race tick %d", s.races, s.curTick);
    LeaveAsk(why);
}

extern "C" void PcRaceSessionOver(const char* why)
{
    if (s.phase != kRunning || s.finished || s.leaving)
        return;
    s.finished = 1;
    if (PcCtmCoopHudEnd())
        KeepResults(SSXApp->Game);          // round K15: a co-op career's event ended: the results screen after it
    UnpinProfiles();
    HostLog("race", "race %d over after race tick %d (%s)", s.races, s.curTick, why);
}

/**
 * Round OL1a (pc/net/match.cpp): heat @p heat of a match starts: the event restarts as the game's own restart does
 * (cGame::restart: the partial restart without a reload, the mode handler's heat restart, every rider's boost bar
 * emptied, the event's start), the race's streams seeded again from (seed, heat) first, and this machine's race goes
 * back to its load: the barrier (PreEvent) holds it until the start, whose first race tick is @p base.
 * @return 1
 */
namespace {
void SeedStreams(unsigned int seed, const char* what);     // below (race_seed)
} // namespace

/**
 * Round HT1 (pc/net/match.cpp, the between-heats card's start): the finish line's Loading sign comes down.
 * cGFFinishlineState::gainFocus shows the load indicator's reason 4 and its update hides it once the results are in;
 * a heat ends in that state before its update gets that far, so the sign stayed up for the rest of the match (the
 * user's "loading indicator in the bottom right" in heat 2). Hidden as the update would.
 */
extern "C" void PcRaceHeatEndSign(struct cGame* game)
{
    cBXLoadIndicator* load = game ? game->LoadIndicator : 0;
    if (load && (load->mLoadIndicators & 1u << 4)) {
        load->Hide(4);
        HostLog("race", "heat %d over: the finish line's Loading sign hidden (its reasons now 0x%x)", PcNetMatchHeat(),
                load->mLoadIndicators);
    }
}

namespace {
/**
 * PcRaceHeatRestart's, PcRaceCareerHeatRestart's and PcRaceEventRestart's restart (@p career 1: a career event's, for
 * the log; round SR1: 2, a solo event's restart: heat 1 again with the load's seeds).
 */
int HeatRestart(struct cGame* game, int heat, int base, int career)
{
    const int restart = career == 2;
    if (restart) {
        career = 0;
        s.restarted = 1;            // (before the drop-in's choice: a restart is a later heat's start)
    }
    s.phase = kLoading;
    s.started = 0;
    s.introEnded = 0;
    s.countdown = 0;
    s.preTicks = 0;
    s.loadTicks = 0;
    s.atFinish = 0;
    s.resetSeen = 0;
    s.resetTick = 0x7FFFFFFF;
    s.heatBase = base;
    s.heldFrames = 0;
    // round HB: a later heat starts at the gate (no helicopter); round HB4: with "dropin 2" a backcountry Race's later
    // heat drops in too: its riders held in the air from the restart (set before it: the restart stands them at the
    // gate, hook rider_reset) to the gate's opening (pc/net/dropin.cpp)
    s.dropIn = PcRaceDropInLaterWanted() ? kDropInLater : kDropInNone;
    PcNetDropInReset();
    SetPadHold(s.desc.intro);
    PcPreRaceBegin(s.desc.intro && s.local >= 0, 0);
    HostLog("race", "heat %d: the event restarts (%s); its first race tick will be %d", heat,
            career ? "cGame::restart: the career handler's next heat and its line-up"
            : restart ? "cGame::restart: a restart, the load's seeds" : "cGame::restart", base);
    // (the hub's DROPIN_HEATS_MARK, ssx3hub/server_exe.py, is the Race's "every heat drops in" below)
    if (s.dropIn == kDropInLater && PcRaceDropInTrick())    // round DT: the backcountry's trick event, no gate
        HostLog("race", "drop-in: heat %d of the trick event: its riders held in the air above their spots from the "
                "restart to its GO (race tick %d), the clock from there", heat, base + kPcDropInCountdown);
    else if (s.dropIn == kDropInLater)
        HostLog("race", "drop-in: every heat drops in (round HB4): heat %d's riders held in the air above their spots "
                "from the restart to the gate's opening (race tick %d)", heat, base + kPcDropInCountdown);
    if (restart)
        SeedStreams(s.desc.seed, "the restart's seeds (the load's)");   // round SR1: as the first attempt's
    else
        SeedStreams(s.desc.seed ^ (0x85EBCA6Bu * (unsigned int)heat), "the heat's seeds");
    PcRollbackFence(career ? "a career event's next heat" : restart ? "a restart" : "a match's next heat");
    PcRaceHeatEndSign(game);                                   // (round HT1: down at the card's start)
    // round K3: a career event's next heat restarts as a match's: cGame::restart's restartHeat runs the handler's next
    // heat (or the same one) with its line-up, and EventStart on path 0 loads its AI riders (initAIRiders,
    // loadRiders). Not the heat standings' own choice (kGFSM_NextHeat): its transport waits on the world's streaming
    // (the focus box's distance) and the AI ticks through it, so the state at the barrier hung on the load's frames (a
    // re-run of a loopback event's log parted from the live run after heat 1's restart; docs/online/CTM3_TECH.md, K3)
    if (career)
        PcCtmBodiesBefore(game);
    game->restart();
    if (career) {
        PcCtmEventHeatComputers(game);  // round K3b: the computers as the offline next heat's new ones (pc/ctm)
        PcCtmBodiesAfter(game);         // round HEATBODY: made again when their characters changed (pc/ctm/heatbody.cpp)
    }
    return 1;
}
} // namespace

extern "C" int PcRaceHeatRestart(struct cGame* game, int heat, int base)
{
    return HeatRestart(game, heat, base, 0);
}

/**
 * Round K3 (pc/ctm/event.cpp): a career event's next heat @p run (a repeated heat counts again) restarts as a match's
 * (cGame::restart: the career handler's next heat and line-up), under the race's load and barrier as
 * PcRaceHeatRestart's; its first race tick @p base. @return 1
 */
extern "C" int PcRaceCareerHeatRestart(struct cGame* game, int run, int base)
{
    return HeatRestart(game, run, base, 1);
}

/**
 * Round SR1 (pc/net/match.cpp): a solo event's restart: the event restarts from heat 1 as a match's next heat does
 * (cGame::restart, its load and barrier), its streams seeded as the load's; its first race tick @p base. @return 1
 */
extern "C" int PcRaceEventRestart(struct cGame* game, int base)
{
    return HeatRestart(game, 1, base, 2);
}

extern "C" int PcRaceLoad(const PcRaceDesc* d, int localSlot)
{
    if (s.phase != kIdle && !s.finished) {
        HostLog("race", "PcRaceLoad: a race is %s", s.phase == kRunning ? "running" : "loading");
        return 0;
    }
    if (!d || d->humans < 1 || d->humans > kHumans || localSlot < -1 || localSlot >= d->humans)
        return 0;
    char why[240];
    if (!PcNetTrackReady(&d->track, why, sizeof why)) {     // round TN: this machine has the race's imported track
        HostLog("race", "PcRaceLoad: %s", why);
        return 0;
    }
    DropRaceTables();                                           // round G2: the previous race's results are over
    PcNetMarathonLoad(d);                                       // round MR: a Marathon run (before the world's load)
    PcNetFreeRideLoad(&d->fr, d->location, d->humans);          // round OF1: the free ride's settings, its pool
    PcNetFormatLoad(d);                                         // round OM1a: the trick format (Showoff)
    PcNetLeaverLoad(d);                                         // round DR1: no wait for a player who left
    PcNetMatchLoad(d);                                          // round OL1a: heats, contact, the host's end
    // the previous race's timeline, pads and cost go; the input files and the log stay for the process
    FileTrack keep[kPcRaceSlots];
    memcpy(keep, s.file, sizeof keep);
    FILE* log = s.log;
    int localFromFile = s.localFromFile, races = s.races;
    unsigned int* tickNs = s.tickNs;
    int capTicks = s.capTicks;
    unsigned int* costHist = s.costHist;
    memset(&s, 0, sizeof s);
    s.costHist = costHist;
    PcNetDropInReset();             // round HB: the drop-in's presentation state (pc/net/dropin.cpp)
    memcpy(s.file, keep, sizeof keep);
    s.log = log;
    s.localFromFile = localFromFile;
    s.races = races;
    s.tickNs = tickNs;
    s.capTicks = capTicks;
    if (!sRings && !(sRings = (Rings*)malloc(sizeof *sRings)))
        HostFatal("race", "no memory for the input rings (%u bytes)", (unsigned int)sizeof *sRings);
    memset(sRings, 0, sizeof *sRings);
    for (int i = 0; i < kPcRaceSlots; i++)
        for (int t = 0; t < kRing; t++)
            sRings->in[i][t].tick = -1;
    for (int i = 0; i < kHumans; i++)
        for (int t = 0; t < kPadRing; t++)
            s.padTick[i][t] = -1;
    s.desc = *d;
    s.local = localSlot;
    s.view = localSlot < 0 ? 0 : localSlot;
    s.curTick = -1;
    s.loggedTick = -1;
    s.phase = kRequested;
    // the other humans' pads are fed, never read from a device: their ports count as connected; the local human's
    // rumble goes to this machine's pad (player 1's device; slots 2-5 have no pad device, so no rumble)
    for (int p = 1; p < kAppInputs; p++)
        PlatInputSetConnected(p, p < d->humans);
    PlatInputRouteRumble(s.local);
    HostLog("race", "load: location %d, path %d, mode %d, event %d, %d human%s + %d AI, seed 0x%08x, intro %d, "
            "rider streams %d, local slot %d", d->location, d->gamePath, d->gameMode, d->gameEvent, d->humans,
            d->humans == 1 ? "" : "s", d->ai, d->seed, d->intro, d->riderStreams, localSlot);
    HostLog("race", "load: the starts: %s", d->sitStart >= 2 ? "sit_start 2, the sit-down start where it applies, the "
            "countdown's riders pushed off at their get-up's halfway (round GS1c)" : d->sitStart == 1 ? "sit_start 1, "
            "the sit-down start where it applies, the countdown's riders held to GO (round GS1)" : "no sit_start, the "
            "old ones (a descriptor made before round GS1b, a re-run of its log, SSX3_SIT_START=0)");
    return 1;
}

extern "C" int PcRaceAtBarrier(void)
{
    return s.phase == kBarrier && !s.started;
}

extern "C" void PcRaceStart(void)
{
    if (s.phase >= kRequested)
        s.started = 1;
}

extern "C" int PcRaceLocalSlot(void)
{
    return s.phase >= kRequested ? s.local : -1;
}

extern "C" void PcRaceSetSpectator(int on)
{
    s.spectator = on != 0;
    PlatInputRouteRumble(on ? -1 : s.local);    // a spectator's pad never rumbles (no rider of its own)
    if (on)
        HostLog("race", "a live spectator's race: slot %d presented, no rider of our own, no rumble", s.local);
}

extern "C" int PcRaceSpectator(void)
{
    return s.phase != kIdle && s.spectator;
}

extern "C" void PcRaceRouteRumble(int slot)
{
    if (s.phase == kIdle || s.spectator)
        return;                                 // (a live spectator's pad never rumbles: round SV1)
    const int port = slot == -2 ? s.local : slot;
    PlatInputRouteRumble(port);
    HostLog("race", "rumble: %s", slot == -2 ? "the local rider's" : slot < 0 ? "none (the rider shown is a computer)"
                                                                               : "the rider shown's slot");
}

extern "C" int PcRaceOwnSlot(void)
{
    return PcRaceSpectator() ? -1 : PcRaceLocalSlot();
}

extern "C" int PcRaceTick(void)
{
    return s.phase == kRunning ? s.curTick : -1;
}

extern "C" int PcRaceActive(void)
{
    return s.phase != kIdle;
}

extern "C" int PcRaceBeforeCountdown(void)
{
    return s.phase != kIdle && !s.finished && !s.countdown;
}

extern "C" int PcRaceDropInEnv(void)
{
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_NET_DROPIN");
        on = e && *e >= '1' && *e <= '3' ? *e - '0' : 0;   // round HB4: 2, every heat and the Marathon; round DT: 3
    }
    return on;
}

extern "C" int PcRaceSitStartEnv(void)
{
    const char* v = getenv("SSX3_SIT_START");
    const char* replay = getenv("SSX3_NET_REPLAY");
    if ((v && !strcmp(v, "0")) || (replay && *replay))
        return 0;
    return v && !strcmp(v, "1") ? 1 : kPcSitStartVersion;  // (round GS1c: SSX3_SIT_START=1, GS1's held get-up: a test)
}

extern "C" int PcRaceSitStartAppend(char* text, int size)
{
    const int v = PcRaceSitStartEnv();
    const int n = (int)strlen(text);
    if (!v || HasKey(text, "sit_start"))
        return 0;
    const int w = snprintf(text + n, (size_t)(size - n), "%ssit_start %d\n", n > 0 && text[n - 1] != '\n' ? "\n" : "", v);
    if (w <= 0 || n + w >= size) {
        text[n] = 0;                // (no room: the caller refuses the race; its own load would add the key)
        return -1;
    }
    return 1;
}

/** Whether a descriptor made on this machine gets round DR1's keys: not a kept log's re-run, nor with @p env at 0. */
static int NewKeys(const char* env)
{
    const char* v = getenv(env);
    const char* replay = getenv("SSX3_NET_REPLAY");
    return !(v && !strcmp(v, "0")) && !(replay && *replay);
}

/** Adds the line "@p key @p v" to descriptor text @p text. @return 1 added, -1 with no room (@p text as it was) */
static int AppendKey(char* text, int size, const char* key, int v = 1)
{
    const int n = (int)strlen(text);
    const int w = snprintf(text + n, (size_t)(size - n), "%s%s %d\n", n > 0 && text[n - 1] != '\n' ? "\n" : "", key, v);
    if (w <= 0 || n + w >= size) {
        text[n] = 0;                // (no room: the caller refuses the race, as sit_start's)
        return -1;
    }
    return 1;
}

extern "C" int PcRaceLeaversEnv(void)
{
    return NewKeys("SSX3_LEAVERS");
}

extern "C" int PcRaceLeaversAppend(char* text, int size)
{
    if (!PcRaceLeaversEnv() || HasKey(text, "leavers") || HasKey(text, "freeride") || HasKey(text, "career"))
        return 0;
    return AppendKey(text, size, "leavers");
}

extern "C" int PcRaceResetLoopsEnv(void)
{
    return NewKeys("SSX3_RESET_LOOPS");
}

extern "C" int PcRaceResetLoopsAppend(char* text, int size)
{
    if (!PcRaceResetLoopsEnv() || HasKey(text, "reset_loops") || !HasKey(text, "track"))
        return 0;
    return AppendKey(text, size, "reset_loops");
}

extern "C" int PcRaceFinishClockEnv(int* c)
{
    const char* v = getenv("SSX3_FINISH_CLOCK");
    // the numbers (PcFinishClockNumber; what they were measured on: docs/online/MODES_ONLINE.md 31.2): a new value here
    // changes the races from then on, not the logs kept before; 903 s is the 2003 network game's (cAI::onlineAICheck)
    static const int kNumbers[kPcFinishClockNumbers] = {75, 60, 30, 15, 10, 903};
    if (!NewKeys("SSX3_FINISH_CLOCK"))
        return 0;
    memcpy(c, kNumbers, sizeof kNumbers);
    if (v && *v)
        sscanf(v, "%d:%d:%d:%d:%d:%d", &c[0], &c[1], &c[2], &c[3], &c[4], &c[5]);
    return 1;
}

extern "C" int PcRaceFinishClockAppend(char* text, int size)
{
    int c[kPcFinishClockNumbers], mode = -1;
    const char* m = strstr(text, "\nmode ");
    if (HasKey(text, "finish_clock") || HasKey(text, "freeride") || HasKey(text, "career") || !m
        || sscanf(m, " mode %d", &mode) != 1 || !FinishClockEvent(mode) || !PcRaceFinishClockEnv(c))
        return 0;
    char line[60];
    snprintf(line, sizeof line, "finish_clock %d %d %d %d %d", c[0], c[1], c[2], c[3], c[4]);
    return AppendKey(text, size, line, c[5]);
}

extern "C" int PcRaceResetLoops(void)
{
    return s.phase != kIdle ? s.desc.resetLoops : 1;
}

extern "C" int PcRaceSitStart(void)
{
    return s.phase != kIdle ? s.desc.sitStart : 0;
}

namespace {

/**
 * Round DT: whether descriptor @p d is the backcountry's trick event (the Backcountry Jam or Showoff, any format: the
 * game's Rival Points event on path 2, mode 6, event 5) with "dropin 3".
 */
bool DropInTrick(const PcRaceDesc& d)
{
    return d.dropIn >= 3 && d.gamePath == kGAMEPATH_MULTIPLAYER && d.gameMode == kGAMEMODE_PNTSCHALLENGE
           && d.gameEvent == kGAMEEVENT_RIVALPOINTS;
}

} // namespace

extern "C" int PcRaceDropInWanted(void)
{
    const PcRaceDesc& d = s.desc;
    // round HB4: "dropin 2" also gives a Marathon run (Peak 1, Peak 2, All Peak: Race, Jam or Showoff; one heat) the
    // drop-in: the career's peak run opens with the helicopter's arrival and its rider's drop from it; round DT:
    // "dropin 3" the backcountry's trick event too (it opens with the helicopter, as the Race: pc/net/intro.cpp)
    const bool event = d.gameMode == kGAMEMODE_RACE || (d.dropIn >= 2 && PcNetMarathonKind(&d)) || DropInTrick(d);
    return s.phase != kIdle && d.dropIn && d.location >= 14 && d.location <= 16 && event && !d.fr.on && d.intro
           && PcNetMatchHeat() <= 1 && !s.restarted;   // (round SR1: a restart is a later heat's start)
}

extern "C" int PcRaceDropInLaterWanted(void)
{
    const PcRaceDesc& d = s.desc;
    return s.phase != kIdle && d.dropIn >= 2 && d.location >= 14 && d.location <= 16
           && (d.gameMode == kGAMEMODE_RACE || DropInTrick(d)) && !d.fr.on && d.intro
           && (PcNetMatchHeat() >= 2 || s.restarted);
}

extern "C" int PcRaceDropInTrick(void)
{
    const PcRaceDesc& d = s.desc;
    return s.phase != kIdle && DropInTrick(d) && d.location >= 14 && d.location <= 16 && !d.fr.on && d.intro;
}

extern "C" int PcRaceDropInBase(void)
{
    return s.phase == kRunning && s.dropIn ? s.heatBase : -1;
}

extern "C" int PcRaceDropInLater(void)
{
    return s.phase != kIdle && !s.finished && s.dropIn == kDropInLater;
}

extern "C" int PcRaceFinished(void)
{
    return s.finished;
}

extern "C" int PcRaceAtFinishLine(void)
{
    return s.phase == kRunning && s.atFinish;
}

/**
 * Round N3H (pc/net/spectate.cpp's nametags): the player name of slot @p slot in the descriptor race (its strUserName:
 * up to 12 characters, NUL-terminated here), empty when the slot has none.
 * @return 1 for a human slot of the race, else 0
 */
extern "C" int PcRaceSlotName(int slot, char* buf, int size)
{
    if (size > 0)
        buf[0] = 0;
    if (s.phase == kIdle || slot < 0 || slot >= s.desc.humans || slot >= kPcRaceSlots || size <= 0)
        return 0;
    int n = 0;
    for (; n < (int)sizeof s.desc.slot[slot].name && n < size - 1 && s.desc.slot[slot].name[n]; n++)
        buf[n] = s.desc.slot[slot].name[n];
    buf[n] = 0;
    return 1;
}

extern "C" int PcRaceGetDesc(PcRaceDesc* out)
{
    if (s.phase == kIdle || !out)
        return 0;
    *out = s.desc;
    return 1;
}

extern "C" int PcRaceNumber(void)
{
    return s.races;
}

extern "C" void PcRaceSetInput(int slot, int tick, const PcPadSample* smp)
{
    if (slot < 0 || slot >= kPcRaceSlots || tick < 0 || !smp || !sRings)
        return;
    Tagged* t = &sRings->in[slot][tick & (kRing - 1)];
    t->tick = tick;
    t->s = *smp;
}

extern "C" int PcRaceGetInput(int slot, int tick, PcPadSample* smp)
{
    if (slot < 0 || slot >= kPcRaceSlots || tick < 0)
        return 0;
    Tagged* t = At(slot, tick);
    if (t && smp)
        *smp = t->s;
    return t != 0;
}

extern "C" int PcRaceSampleAt(int slot, int tick, PcPadSample* smp)
{
    if (slot < 0 || slot >= kPcRaceSlots || tick < 0 || !smp)
        return 0;
    *smp = SampleFor(slot, tick);           // round K11: as the simulation feeds the slot (its prediction too)
    return 1;
}

extern "C" int PcRaceAiTick(int raceTick)
{
    if (s.phase != kRunning || raceTick < 0 || raceTick > s.curTick)
        return -1;
    return raceTick - (raceTick < s.resetTick ? s.offsetPre : s.offset);
}

extern "C" void PcRaceManualStart(void)
{
    sManual = 1;
}

extern "C" void PcRaceSetFrameHook(void (*fn)(struct cGame* game))
{
    sFrameHook = fn;
}

/**
 * net_results_menu (cOVState_FINAL_STANDINGS::onGainTransition): a descriptor race's results get the 2003 network
 * game's menu, its one choice: 8, leave (the race's choices, Restart, Replay, Transport, would run a race no other
 * machine runs).
 * @param state the final standings overlay (unused)
 * @return 1 in a descriptor race's results
 */
extern "C" int PcHook_net_results_menu(struct cUIState* state)
{
    (void)state;
    return s.results;
}

/**
 * net_results_name (cOVState_FINAL_STANDINGS::onGainTransition, a row's name just set): in a descriptor race a human's
 * row reads its player's name (the race's: the hub's account name, ssx3_online.bat's), every human's. The game names
 * the first two humans only (cBENewPlayerInterface::getRiderName: the record's name, else PLAYER 1 / PLAYER 2) and the
 * rest by their characters. A human without a name keeps the game's text.
 * @param text  the row's name
 * @param rider the row's rider (cRider::mAIIndex: cGameModeMan::iCharRank's)
 */
extern "C" void PcHook_net_results_name(struct cUIText* text, int rider)
{
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (s.phase == kIdle || !text || !ai)
        return;
    if (PcCtmCoopResultsDuo()) {            // round K15: co-op Freestyle: the duo's row, then the simulated riders'
        if (rider == 0)
            text->setAsciiString("Duo");
        return;
    }
    for (int k = 0; k < s.desc.humans && k < kPcRaceSlots; k++) {
        cRider* r = ai->Players[k];
        char name[24];
        if (r && r->mAIIndex == rider && PcRaceSlotName(k, name, sizeof name) && name[0]) {
            PcNetFormatRowName(rider, name, sizeof name);   // round OM1a: a Showoff rider who finished on AUTO
            text->setAsciiString(name);
            HostLog("race", "results: rider %d is P%d, %s", rider, k + 1, name);
            return;
        }
    }
}

/**
 * net_results_highlight (cOVState_FINAL_STANDINGS::onGainFocus, before its rows' fades; round N7): the game pulses the
 * rows of humans 1 and 2 (cBENewPlayerInterface::getHumanRider 0 and 1, the split screen's two players, both at the
 * screen), so a descriptor race marked slots 0 and 1 whoever played here (the user's results: rows 4 and 5, two other
 * players). In a descriptor race's results the local human's row pulses instead, the one human this machine has;
 * where the game marks none (Multi Play's trick events) none is marked.
 * @param state  the final standings overlay
 * @param first  the game's "mark human 1": cleared when the local human was marked here
 * @param second the game's "mark human 2": cleared likewise
 */
extern "C" void PcHook_net_results_highlight(struct cUIState* state, int* first, int* second)
{
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (s.results && s.spectator && (*first || *second)) {
        *first = *second = 0;                   // round SV1: a spectator has no row of its own
        HostLog("race", "results: no row marked (a spectator)");
        return;
    }
    if (PcTableOn(state) || PcCtmCoopResultsRun()) {  // round DUOUI: by team: its own colours mark it
        *first = *second = 0;
        return;
    }
    if (!s.results || !ai || s.view < 0 || s.view >= kHumans || !ai->Players[s.view] || (!*first && !*second))
        return;
    int row = cGameModeMan_iRanking[PcCtmCoopResultsDuo() ? 0 : ai->Players[s.view]->mAIIndex] + 1;
    char buf[32];
    snprintf(buf, sizeof buf, str_riderpct_d, row);
    cOVState_triggerTextFade(state, buf, str_at_TextPulseWhiteOrange);
    snprintf(buf, sizeof buf, str_timePointspct_d, row);
    cOVState_triggerTextFade(state, buf, str_at_TextPulseWhiteOrange);
    *first = *second = 0;
    HostLog("race", "results: the local human's row marked: P%d, row %d", s.view + 1, row);
}

namespace {

/**
 * Round AF (fork issue #25): a Race's results (no match over heats: its rows are the match's) read "DNF" on every row
 * whose rider did not finish. The game writes it on its two humans' rows only; an AI rider's or slots 2-5's row read
 * the did-not-finish time (360000 ticks: "100:00").
 * @return the rows marked
 */
int MarkRaceDnfRows(const cUIState* st, const cAI* ai)
{
    int marked = 0;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < kPcRaceSlots && st->mpScreen; i++) {
        const int r = cGameModeMan_iCharRank[i];
        if (r < 0 || r >= kPcRaceSlots || !cGameModeMan::bDidNotFinish[r])
            continue;
        char buf[32];
        snprintf(buf, sizeof buf, str_timePointspct_d, i + 1);
        cUIThing* t = cUIScreen_getObjectByHashName(st->mpScreen, GetHashValue32(buf));
        if (!t)
            continue;
        ((cUIText*)t)->setAsciiString("DNF");
        marked++;
    }
    return marked;
}

const int kRaceDnfTicks = 360000;       // cGMMPRaceHandler's did-not-finish time (100 minutes)
int sFinishLogged = -1;                 // round AF: the race and heat whose finish was logged (its first simulation)

} // namespace

namespace {

/**
 * Round MR (fork issue #24): a Marathon run's results (hook marathon_results: the final standings) read as an online
 * race's. The game fills them as its peak events' rival challenge (game modes 5 and 6 on game path 0): the title
 * "Rival Challenge" and, for a time run, two rows and the challenge's won or lost line. The title is the network
 * game's results' (game path 2's, as every online race); a time run's help line is hidden, as a 3-6 rider online
 * race's (the game shows it with two riders only). Its rows (all: PcNetFormatResultsRows), DNF and medals follow
 * (PcHook_net_results_medals); a points run's are its format's (Jam, Showoff).
 * @return 1 in a Marathon run, else 0
 */
int MarathonResults(const cUIState* st)
{
    if (!PcNetMarathonOn() || !st->mpScreen)
        return 0;
    if (cUIThing* t = cUIScreen_getObjectByHashName(st->mpScreen, GetHashValue32(str_title_b)))
        ((cUIText*)t)->setUnicodeStringByID(GetHashValue32(str_kT_OVRCMNMultiPlayResults));
    cUIThing* help = cUIScreen_getObjectByHashName(st->mpScreen, GetHashValue32(str_helptext_b));
    if (help && cBENewRaceInterface_newRace.cGameMode == 5)
        help->setVisible(0);
    // round MR2: the event line names the run and its mode ("Peak 2 Race", "All Peak Jam": the game's own names for
    // its peak runs; "Peak 1 Showoff"), where the game wrote the start's location and the event ("Happiness - Race")
    static char kTrackEvent[] = "track_event";
    char line[48];
    cUIThing* ev = cUIScreen_getObjectByHashName(st->mpScreen, GetHashValue32(kTrackEvent));
    if (ev && PcNetMarathonTitle(s.desc.gameEvent, s.desc.format, line, sizeof line)) {
        ((cUIText*)ev)->setAsciiString(line);
        HostLog("race", "results: the event line reads \"%s\"", line);
    }
    return 1;
}

} // namespace

/**
 * net_results_medals (cOVState_FINAL_STANDINGS::onGainTransition, its medals just set; round N7): the screen has one
 * gold, one silver and one bronze icon, by the first three rows, and the game shows the medal of each of its two
 * humans (getHumanRider 0 and 1) placed in the first three, in a final heat (cGameModeMan::iHeatNum 3: a Multi Play
 * race's) or a challenge; in Multi Play's trick events the better human's alone, none on a tie. A descriptor race
 * holds up to six humans: the rule is applied to every human (an AI rider's place gets none). Outside the game's
 * cases the medals stay as the game left them.
 * @param state the final standings overlay
 */
extern "C" void PcHook_net_results_medals(struct cUIState* state)
{
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (PcCtmCoopResultsScreen(state))
        return;                                                 // round K15: a co-op career's event (pc/ctm)
    PcNetMatchResultsScreen(state);                             // round OL1a: a match's rows read its totals
    const int marathon = MarathonResults(state);                // round MR: a Marathon run's title and help line
    if (PcCtmRunResultsScreen(state)) {                         // round K16: a career's peak run (pc/ctm)
        if (ai && cBENewRaceInterface_newRace.cGameMode == 5)
            MarkRaceDnfRows(state, ai);
        return;
    }
    if (!s.results || !ai || PcNetFormatResultsScreen(state))  // round OM1a: a Showoff's medals and outcome line
        return;
    if ((cBENewRaceInterface_newRace.cGameMode == 0 || marathon) && PcNetMatchHeats() < 2) {
        const int marked = MarkRaceDnfRows(state, ai);          // round AF: every did-not-finish row reads DNF
        if (marked)
            HostLog("race", "results: %d rows read DNF", marked);
    }
    char* const icon[3] = {str_gold, str_silver, str_bronze};
    int mode = cBENewRaceInterface_newRace.cGameMode, heat = SSXApp->GameModeMan->iHeatNum;
    if (heat != 3 && mode != 5 && mode != 6) {
        HostLog("race", "results: no medals (heat %d, event mode %d: the game's rule)", heat, mode);
        return;
    }
    int trick = (mode >= 1 && mode <= 3) || ((mode == 5 || mode == 6) && !marathon); // MR: a time run: a race's
    int best = -1, tie = 0;
    for (int k = 0; k < s.desc.humans && k < kHumans; k++) {
        const cPlayer* pl = ai->Players[k];
        if (!pl)
            continue;
        int r = pl->mAIIndex;
        if (best < 0 || cGameModeMan_iRanking[r] < cGameModeMan_iRanking[best])
            best = r;
    }
    for (int k = 0; k < s.desc.humans && k < kHumans; k++) {
        const cPlayer* pl = ai->Players[k];
        if (pl && best >= 0 && pl->mAIIndex != best
            && cGameModeMan::uiFinalScores[pl->mAIIndex] == cGameModeMan::uiFinalScores[best])
            tie = 1;
    }
    char shown[40] = "";
    int n = 0;
    for (int m = 0; m < 3; m++)
        cUIState_hideObjSafe(state, icon[m]);
    for (int k = 0; k < s.desc.humans && k < kHumans; k++) {
        const cPlayer* pl = ai->Players[k];
        if (!pl)
            continue;
        int place = cGameModeMan_iRanking[pl->mAIIndex];
        if (place < 0 || place > 2 || (trick && (pl->mAIIndex != best || tie)))
            continue;
        if (marathon && cGameModeMan::bDidNotFinish[pl->mAIIndex])
            continue;                                           // MR: a run's did-not-finish gets no medal
        cUIState_showObjSafe(state, icon[place]);
        n += snprintf(shown + n, sizeof shown - (size_t)n, "%sP%d %s", n ? ", " : "", k + 1, icon[place]);
        if (n >= (int)sizeof shown)
            n = (int)sizeof shown - 1;
    }
    HostLog("race", "results: medals (every human's): %s", n ? shown : "none");
}

/** Round AF: the test fault SSX3_RACE_MISS_TEST, a rider who misses the finish line (pc/net/race.h). */
extern "C" int PcRaceMissTest(int rider)
{
    static int sMiss = -2;
    if (sMiss == -2) {
        const char* e = getenv("SSX3_RACE_MISS_TEST");
        sMiss = e && *e >= '0' && *e <= '9' ? atoi(e) : -1;
    }
    if (sMiss < 0 || rider != sMiss || s.phase == kIdle)
        return 0;
    static int sLogged = -1;
    if (sLogged != s.races * 1024 + PcNetMatchStage() && !PcRollbackResimulating()) {
        sLogged = s.races * 1024 + PcNetMatchStage();  // (round SR1: the stage: a restart's heat 1 is new)
        HostLog("race", "race %d: rider %d misses the finish line at race tick %d (SSX3_RACE_MISS_TEST, a test fault)",
                s.races, rider, s.curTick);
    }
    return 1;
}

/**
 * Round AF (fork issue #25), from hook net_event_finish (cGameModeMan::raceFinish, right after cGMMPRaceHandler ranked
 * the riders): an online Race's places once every human has crossed. The handler gives each rider still on the course
 * the game's estimate (cRider::estimateFinishTick: the race clock plus its distance left at its average speed) and
 * ranks by time. A rider past its track path's end without the finish line's event (an AI rider stood at the bottom of
 * a backcountry course: round EV's known issue) has a negative distance left: its estimate fell before the clock, and
 * it was placed ahead of humans who crossed after it. Here a rider who did not cross is never placed ahead of one who
 * did: an estimate later than every crossing stays its result (the 2003 game's projection for a rider still racing);
 * an earlier one is a did-not-finish (360000, the handler's). The places are then the crossings and the projections by
 * time, the did-not-finish riders after them by their estimate, equal times in rider order (an insertion sort: the same
 * places on every machine). A race whose every estimate is after every crossing keeps the game's tables untouched.
 * The game's tables only (no rider state): the results, the server's standings line and the hub read them.
 * @param rider the rider whose result the handler just stored
 */
extern "C" void PcRaceEventFinish(int rider)
{
    cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (s.phase == kIdle || !gm || !ai || gm->iCurrModeHandler != cGameModeMan::kHANDLER_MPRACE
        || !gm->bAreResultsLocked || !cAI_isRaceFinished(ai) || rider < 0 || rider >= kPcRaceSlots)
        return;
    const int n = ai->NumberOfRidersAllocated < kPcRaceSlots ? ai->NumberOfRidersAllocated : kPcRaceSlots;
    int key[kPcRaceSlots], crossed[kPcRaceSlots], dnf[kPcRaceSlots], order[kPcRaceSlots];
    int latest = -1, act = 0;
    for (int i = 0; i < n; i++) {
        const cRider* r = ai->Riders[i];
        key[i] = (int)cGameModeMan::uiFinalScores[i];
        // crossed: its own finish tick is its result (an AI rider crossing after the race's end keeps its estimate)
        crossed[i] = r && r->mFinishTime >= 0.0f && !cGameModeMan::bDidNotFinish[i] && key[i] == r->mFinishTick;
        if (crossed[i] && key[i] > latest)
            latest = key[i];
    }
    // round DR1: a rider the race ended without keeps its time of that end: the handler estimates every rider still out
    // again whenever a computer rider crosses after it, and the race's clock stands still by then, so the time of one
    // near the line fell to the clock's (the computers' own times do so, as in the 2003 game)
    for (int k = 0; k < kHumans && k < ai->NumberOfPlayersAllocated; k++) {
        const cRider* r = PcNetLeaverOut(k) ? ai->Players[k] : 0;
        const int i = r ? r->mAIIndex : -1;
        if (i < 0 || i >= n)
            continue;
        if (!sRoll.leaverTime[i]) {
            sRoll.leaverTime[i] = key[i];
        } else if (key[i] != sRoll.leaverTime[i]) {
            key[i] = sRoll.leaverTime[i];
            cGameModeMan::uiFinalScores[i] = (unsigned int)key[i];
            act = 1;
        }
    }
    for (int i = 0; i < n; i++) {
        const int was = cGameModeMan::bDidNotFinish[i] != 0;
        dnf[i] = !crossed[i] && (was || key[i] <= latest);
        act |= dnf[i] && (was ? key[i] != kRaceDnfTicks : 1);  // (the handler re-estimates a marked rider each time)
    }
    if (sFinishLogged != s.races * 1024 + PcNetMatchStage() && !PcRollbackResimulating()) {
        sFinishLogged = s.races * 1024 + PcNetMatchStage();    // (round SR1: the stage, as above)
        char line[400];
        int k = 0;
        for (int i = 0; i < n && k < (int)sizeof line - 70; i++) {
            const cRider* r = ai->Riders[i];
            if (crossed[i] || !r)
                k += snprintf(line + k, sizeof line - (size_t)k, "%s%d: crossed, %d", i ? "; " : "", i, key[i]);
            else
                k += snprintf(line + k, sizeof line - (size_t)k, "%s%d: not across, %s %d, %.0f cm left", i ? "; " : "",
                              i, cGameModeMan::bDidNotFinish[i] ? "did not finish" : "estimate", key[i],
                              r->mDistToFinish);
        }
        HostLog("race", "race %d at the finish (race tick %d; rider: state, time): %s", s.races, s.curTick, line);
    }
    if (!act)
        return;
    for (int i = 0; i < n; i++) {
        order[i] = i;
        if (!dnf[i] || cGameModeMan::bDidNotFinish[i])
            continue;
        if (!PcRollbackResimulating())
            HostLog("race", "race %d: rider %d did not cross the finish line; its estimate %d is not after the last "
                    "crossing (%d): did not finish", s.races, i, key[i], latest);
        cGameModeMan::bDidNotFinish[i] = 1;
    }
    for (int i = 1; i < n; i++) {               // (dnf, time, rider), smallest first: a stable insertion sort
        const int r = order[i];
        int j = i;
        while (j > 0 && (dnf[order[j - 1]] > dnf[r] || (dnf[order[j - 1]] == dnf[r] && key[order[j - 1]] > key[r]))) {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = r;
    }
    const int before = cGameModeMan_iRanking[rider];
    for (int p = 0; p < n; p++) {
        cGameModeMan_iRanking[order[p]] = p;
        cGameModeMan_iCharRank[p] = order[p];
        if (dnf[order[p]])
            cGameModeMan::uiFinalScores[order[p]] = kRaceDnfTicks;
    }
    cRider* r = ai->Riders[rider];
    if (r && cGameModeMan_iRanking[rider] >= 3)
        r->ShouldCelebrateAtFinish = 0;         // the handler's rule (4th or worse) on the new place
    else if (r && before >= 3 && !cGameModeMan::bDidNotFinish[rider])
        r->ShouldCelebrateAtFinish = 1;         // (the rider's default, which the handler cleared)
}

/**
 * net_results_records (cOVStateManager_gotoOverlay, the event's end, a top-5 table took a score; round RS, fork issue
 * #11): a descriptor race has no records screen (cOVState_TOPTIMES: "save the records?"), as the 2003 network game had
 * none: its results come next. The tables took the scores of slots 0 and 1 (the game's two human profiles), whoever
 * plays here, ridden on maxed stats; they are put back at the race's end (RestoreHighScores). Online records are the
 * hub's (global leaderboards, later).
 * @param event the event (cGameEvent; unused)
 * @return 1 in a descriptor race
 */
extern "C" int PcHook_net_results_records(int event)
{
    (void)event;
    if (s.phase == kIdle)
        return 0;
    HostLog("race", "results: no records screen (online: the 2003 network game's way)");
    return 1;
}

/**
 * net_results_leave (cOVStateManager_gotoNextOverlay, the final standings' choice 8): in a descriptor race's results,
 * back to the menus (no Quit dialog), as the 2003 network game's leave did. Round CF: at the game frame's end
 * (LeaveAsk): the choice is taken in cOVStateManager_update, and the frame runs on after it.
 * @param choice the choice (8)
 * @return 1 when handled
 */
extern "C" int PcHook_net_results_leave(int choice)
{
    (void)choice;
    if (s.leaveWhy[0])
        return 1;                       // asked already in this frame
    if (!s.results || s.leaving || !SSXApp || !SSXApp->Game)
        return 0;
    if (CoopEvent() && PcHubCtmReadyState()) {  // round COSCREEN: both players' results: until both are done
        PcHubCtmReady();
        s.resultsReady = 1;
        return 1;
    }
    LeaveAsk("the player's choice");
    return 1;
}

/**
 * snd_speaker (cSSXAudio::PlayPositional, before the radius): in a descriptor race a human with no view on this
 * machine (mViewIndex -2: another machine's, race_players) speaks as an AI rider does: the 100 m radius, no side pan.
 * @param isHuman  the speaker is a human (cleared for another machine's)
 * @param viewport the speaker's view
 */
extern "C" void PcHook_snd_speaker(int* isHuman, int viewport)
{
    if (s.phase != kIdle && *isHuman && viewport < 0)
        *isHuman = 0;
}

/**
 * snd_one_view (cSSXAudio::Calc3DPos): a descriptor race has one full-screen view on each machine, so a voice the
 * split screen would put on its view's side (cSSXAudio::PlayPositional, BeginChatter: Multi Play's humans) is placed
 * by its position as in single player.
 * @param source the voice (unused)
 * @return 1 in a descriptor race
 */
extern "C" int PcHook_snd_one_view(struct cBankMonitorInstance* source)
{
    (void)source;
    return s.phase != kIdle;
}

extern "C" void PcRaceSkipFrame(void)
{
    s.skipFrame = 1;
}

extern "C" int* PcRaceRollLeavers(void)
{
    return &sRoll.leavers;
}

extern "C" PcFinishClock* PcRaceRollFinishClock(void)
{
    return &sRoll.finishClock;
}

extern "C" int PcRaceRiderResult(int rider, unsigned int* value, int* points, int* dnf)
{
    if (s.phase == kIdle || rider < 0 || rider >= kPcRaceSlots)
        return 0;
    *points = (s.desc.gameMode >= 1 && s.desc.gameMode <= 3) || s.desc.gameMode == 6;
    *dnf = cGameModeMan::bDidNotFinish[rider] != 0;
    *value = cGameModeMan::uiFinalScores[rider];
    return 1;
}

extern "C" int PcRaceHasComputer(int rider)
{
    return s.phase != kIdle && s.desc.gameMode == 0 && !s.desc.ctm.on && rider >= s.desc.humans && rider < kPcRaceSlots
           && rider < s.desc.humans + s.desc.ai;
}

extern "C" void PcRaceLeaversClear(void)
{
    sRoll.leavers = 0;
    memset(&sRoll.finishClock, 0, sizeof sRoll.finishClock);
    memset(sRoll.leaverTime, 0, sizeof sRoll.leaverTime);
}

extern "C" void PcRaceRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(size_t)&sRoll;
    *hi = *lo + sizeof sRoll;
}

namespace {

/** Round COSCREEN: a co-op career's event (its results wait for both players). */
int CoopEvent()
{
    return s.desc.ctm.on == 2 && !s.desc.fr.on;
}

/** The results' time-out in seconds (SSX3_RACE_RESULTS; default 30; 0: no results, back to the menus at once). */
int ResultsSeconds()
{
    const char* e = getenv("SSX3_RACE_RESULTS");
    return e && *e ? atoi(e) : 30;
}

/** The overlay on top of the game's UI stack (cOVState::mOVID; 0: none). */
int TopOverlay(const cGame* game)
{
    if (!game || !game->UI)
        return 0;
    const cOVState* st = (const cOVState*)game->UI->mStateStack.getCurrentState();
    return st ? st->mOVID : 0;
}

/** Round LS: the last race's standings (PcRaceLastResults), kept when they are logged. */
struct LastResults {
    int count, race, local;
    PcRaceDesc desc;
    PcRaceResultRow row[kPcRaceSlots];
} sLast;

/** Rider @p i's cheat character, if a computer rides as one, into its row @p r. */
void RowGuest(PcRaceResultRow* r, int i)
{
    r->guest[0] = 0;
    r->cheat = 0;
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (i >= s.desc.humans && gm && gm->iCheatCharacters[i] > 0) {
        const char* n = cBECharacterInterface_getShortNameByCharacter(cBE_getInterface_Fv(cBE_getBE(), 2),
                                                                      gm->iCharacters[i], gm->iCheatCharacters[i]);
        snprintf(r->guest, sizeof r->guest, "%s", n ? n : "");
        r->cheat = gm->iCheatCharacters[i];
    }
}

/**
 * Round LS: the race's standings now into @p rows (a format's or a match's results over the game's tables; round PO:
 * also the podium's order, pc/net/podium.cpp). @return the rows written
 */
int StandingsNow(const cGame* game, PcRaceResultRow* rows, int maxRows)
{
    int riders = game && game->AI ? game->AI->NumberOfRidersAllocated : 0;
    int count = 0;
    for (int i = 0; i < riders && i < kPcRaceSlots && count < maxRows; i++) {
        PcRaceResultRow& r = rows[count++];
        const cRider* rd = game->AI->Riders[i];
        r.rider = i;
        r.place = cGameModeMan_iRanking[i] + 1;
        r.score = (int)cGameModeMan::uiFinalScores[i];
        r.dnf = cGameModeMan::bDidNotFinish[i] != 0;
        r.autoRode = i < s.desc.humans && (PcNetSlotOnAuto(i) || PcNetLeaverOut(i));   // (round DR1: out for good)
        r.character = rd ? (int)cBELibrary_getCharacterID(rd->mAIIndex) : -1;
        RowGuest(&r, i);
        int sc, pl, dnf, au, fin;
        if (i < s.desc.humans && PcNetFormatSlotResult(i, &sc, &pl, &dnf, &au)) {
            r.score = sc, r.place = pl, r.dnf = dnf, r.autoRode = au;  // round VF: the format's word (issue #8)
        }
        if (PcNetMatchSlotTotal(i, &sc, &fin))
            r.score = sc, r.dnf = !fin;         // a match: its total over the heats (its places are in the tables)
    }
    return count;
}

/**
 * Round K16: a solo career's Freestyle event ranks six, of whom three are there (the player and two for the podium):
 * the others' rows into sLast, as the game's own list has them.
 */
void SimulatedRows(const cGame* game)
{
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (s.desc.ctm.on != 1 || s.desc.humans != 1 || !PcCtmTrickOn() || !gm || !game || !game->AI
        || sLast.count != game->AI->NumberOfRidersAllocated)
        return;
    for (int i = sLast.count; i < kPcRaceSlots; i++) {
        const int place = cGameModeMan_iRanking[i] + 1;
        if (place < 1 || place > kPcRaceSlots)
            break;
        PcRaceResultRow& r = sLast.row[sLast.count++];
        memset(&r, 0, sizeof r);
        r.rider = i;
        r.place = place;
        r.score = (int)cGameModeMan::uiFinalScores[i];
        r.character = gm->iCharacters[i];
        RowGuest(&r, i);
    }
}

/** Round LS: the race's standings into sLast (a format's or a match's results over the game's tables). */
void KeepResults(const cGame* game)
{
    sLast.race = s.races;
    sLast.local = s.local;
    sLast.desc = s.desc;
    PcCtmRunPlaces();                           // round K16: a career's peak run: by its riders' times or points
    sLast.count = StandingsNow(game, sLast.row, kPcRaceSlots);
    int coop = sLast.count;                     // round K15: a co-op career's rival event: not its podium's actors
    if (PcCtmCoopResultsRows(&coop) && coop < sLast.count)
        sLast.count = coop;
    SimulatedRows(game);
    for (int i = 0; i < 2; i++)                 // ... co-op Freestyle: each player's own points
        if (PcCtmCoopResultsOwn(i, &sLast.row[i].score, &sLast.row[i].place)) {
            sLast.row[i].dnf = 0;
            sLast.count = 2;
        }
    char tags[64];                              // round VF (fork issue #8): the results screen's AUTO tags
    int n = 0;
    for (int i = 0; i < sLast.count && n < (int)sizeof tags - 8; i++)
        n += sLast.row[i].autoRode ? snprintf(tags + n, sizeof tags - (size_t)n, " %d", sLast.row[i].rider) : 0;
    HostLog("race", "race %d results: AUTO for %s", s.races, n ? tags + 1 : "nobody (each rider its own result)");
}

/** The race's standings at its end (simulation state, the same on every machine): each rider's place and score. */
void LogStandings(const cGame* game)
{
    KeepResults(game);
    char line[400];
    int n = 0, riders = game && game->AI ? game->AI->NumberOfRidersAllocated : 0;
    for (int i = 0; i < riders && i < kPcRaceSlots && n < (int)sizeof line - 60; i++)
        n += snprintf(line + n, sizeof line - n, "%s%d: place %d, score %u%s", i ? "; " : "", i,
                      PcCtmEventPlace(i), cGameModeMan::uiFinalScores[i],
                      cGameModeMan::bDidNotFinish[i] ? " (did not finish)" : "");
    HostLog("race", "race %d standings (rider: place, final score): %s", s.races, n ? line : "none");
    // round H3: each rider's character (the AI riders' are the game's pick at the load): the service's results
    n = 0;
    for (int i = 0; i < riders && i < kPcRaceSlots && n < (int)sizeof line - 20; i++) {
        const cRider* r = game->AI->Riders[i];
        n += snprintf(line + n, sizeof line - n, "%s%d: %d", i ? "; " : "", i,
                      r ? (int)cBELibrary_getCharacterID(r->mAIIndex) : -1);
    }
    HostLog("race", "race %d characters (rider: character): %s", s.races, n ? line : "none");
    PcNetMarathonLogResults(game, s.races); // round MR: a Marathon run's times or points, places, locations
    PcNetFormatLogResults(game, s.races);   // round OM1a: a Showoff's result (outcome, scores, DNF, AUTO): the hub's
}

/**
 * Back to the menus after a race (the results' end, or at once without them): the game module ends (cGame_exit, as
 * the 2003 network game's leave did), the race is over for this process (idle: offline play from the menus is
 * classic), and the input routing is the boot's again. (The online session ended at the race's end.)
 */
void LeaveToMenus(struct cGame* game, const char* why)
{
    DropRaceTables();
    RestoreHighScores("the leave");         // round RS: whatever the results' replay entered since the race's end
    sHighScoresKept = 0;
    RestorePlayers("the leave");
    s.leaving = 1;
    if (s.results)
        HostLog("race", "back to the menus (%s, %.1f s after the results began)", why,
                (HostMonotonicNs() - s.resultsNs) / 1e9);
    else
        HostLog("race", "back to the menus (%s)", why);
    s.results = 0;
    cGame_exit(game, 0);
    for (int p = 1; p < kAppInputs; p++)
        PlatInputSetConnected(p, 0);
    PlatInputRouteRumble(0);
    SetPadHold(0);
    s.phase = kIdle;
}

/**
 * Round CF: SSX3_RESULTS_PRESS=S[,S...] (a test) presses Cross on this machine's pad S seconds into the results (each
 * once; at most 8): the overlays go on as a player's presses take them, to the final standings' choice (8: hook
 * net_results_leave), the user's way out of a Jam's results on Tokyo Megaplex that crashed 0.7.0.
 * @param game the game module (the overlay on top, logged)
 * @param secs the results' age in seconds
 */
void ResultsPress(const struct cGame* game, double secs)
{
    static double sAt[8];
    static int sCount = -1;
    if (sCount < 0) {
        sCount = 0;
        for (const char* e = getenv("SSX3_RESULTS_PRESS"); e && *e && sCount < 8;) {
            char* end = 0;
            double v = strtod(e, &end);
            if (end == e)
                break;
            sAt[sCount++] = v;
            e = *end == ',' ? end + 1 : end;
        }
    }
    if (s.resultsPressed >= sCount || secs < sAt[s.resultsPressed])
        return;
    HostLog("race", "SSX3_RESULTS_PRESS: Cross at %.1f s of the results (overlay %d on top)", secs, TopOverlay(game));
    s.resultsPressed++;
    PlatInputTestPress(0, kCrossButton, kTestPressFrames);
}

/**
 * Round CF: a leave asked inside a game frame: the results' choice (taken in cOVStateManager_update), the online pause
 * menu's Quit (in the UI's update), the host's end or a free ride's end (PcRaceLeave). cGame::update looks for the
 * next module (canUpdate_2306B8) only at its top, so the frame runs on after the choice; LeaveToMenus there put the
 * player's own records back at once (RestorePlayers) and turned the race's hooks off, and the frame's
 * cGame::activatePauseMenu read the local rider's controller id from those records: -1 on a machine whose menus never
 * gave that player a pad, and SSXApp->Inputs[-1] (InputPads[1], whose first word, 0x18, it read as a pointer) crashed
 * the user's client (0.7.0: the results' leave of an online Jam on Tokyo Megaplex). So the leave is only noted here
 * and made where the time-out's and an abort's are made, between the game's frames: at this frame's end (hook
 * update_end: PcRaceFrameEnd) or the next frame's start (race_hold). The rest of the frame runs as the race's, and
 * cGame_exit's next module stops the frames after the leave.
 * @param why logged (copied)
 */
void LeaveAsk(const char* why)
{
    s.leaving = 1;
    snprintf(s.leaveWhy, sizeof s.leaveWhy, "%s", why);
}

/**
 * Round CF: makes the leave asked in this frame (LeaveAsk), if any: the race's profiles unpinned (PcRaceLeave's;
 * done already at a race's end), then LeaveToMenus.
 * @return 1 when there was one
 */
int LeaveAsked(struct cGame* game)
{
    if (!s.leaveWhy[0] || !game)
        return 0;
    char why[sizeof s.leaveWhy];
    memcpy(why, s.leaveWhy, sizeof why);
    s.leaveWhy[0] = 0;
    UnpinProfiles();
    LeaveToMenus(game, why);
    return 1;
}

/**
 * Round COSCREEN: a co-op career event's results: the time-out counts from the first list (the awards' or the results';
 * the podium before them took most of it), the awards' list goes on by itself, and the results stay until both players
 * are done (the hub tells each the other's: the event's server is gone). @p ov the overlay on top.
 * @return 1 when they are over
 */
int CoopResultsFrame(struct cGame* game, int ov, unsigned long long now)
{
    PcHubListen();
    const int list = ov == kOVSTATE_REWARDS || ov == kOVSTATE_FINAL_STANDINGS;
    if (list && !s.resultsListNs)
        s.resultsListNs = now;
    if (!s.resultsListNs)
        return now - s.resultsNs >= kCoopPodiumMost * 1000000000ull;
    const double secs = (now - s.resultsListNs) / 1e9;
    if (ov == kOVSTATE_REWARDS && secs >= kCoopAwards && !s.resultsAwards) {
        s.resultsAwards = 1;
        HostLog("race", "the results: the awards' list goes on by itself (%.1f s)", secs);
        PlatInputTestPress(0, kCrossButton, kTestPressFrames);
    }
    const int state = PcHubCtmReadyState(), left = (int)(ResultsSeconds() - secs + 0.999);
    if (ov == kOVSTATE_FINAL_STANDINGS)
        PcCtmCoopResultsWait((cUIState*)game->UI->mStateStack.getCurrentState(), s.resultsReady, state == 2,
                             left > 0 ? left : 0);
    if (s.resultsReady && state != 1) {
        LeaveToMenus(game, state ? "both players are done" : "the player's choice (nobody to wait for)");
        return 0;
    }
    return secs >= ResultsSeconds();
}

/** A frame of the results: the overlays shown (logged), and the time-out (not while a save dialog is up). */
void ResultsFrame(struct cGame* game)
{
    unsigned long long now = HostMonotonicNs();
    if (!s.results) {
        s.results = 1;
        s.resultsNs = now;
        s.resultsOverlay = -1;
        s.resultsPressed = 0;
        s.resultsListNs = 0;
        s.resultsReady = s.resultsAwards = 0;
        HostLog("race", "the results: until the player leaves them (the final standings' choice) or %d s",
                ResultsSeconds());
    }
    ResultsPress(game, (now - s.resultsNs) / 1e9);
    PcCtmCoopResultsFrame(game && game->UI ? (const cUIState*)game->UI->mStateStack.getCurrentState() : 0);   // (K16)
    int ov = TopOverlay(game);
    if (ov != s.resultsOverlay) {
        HostLog("race", "the results: overlay %d on top (%.1f s)", ov, (now - s.resultsNs) / 1e9);
        s.resultsOverlay = ov;
    }
    int saving = ov == kOVSTATE_SAVEOPTIONS || ov == kOVSTATE_SAVEPROMPT || ov == kOVSTATE_AUTOSAVE
                 || ov == kOVSTATE_SAVEREPLAY;
    if (!saving && !s.leaving && (CoopEvent() ? CoopResultsFrame(game, ov, now)
                                  : now - s.resultsNs >= (unsigned long long)ResultsSeconds() * 1000000000ull))
        LeaveToMenus(game, "the time-out");
}

} // namespace

extern "C" int PcRaceStandingsNow(PcRaceResultRow* rows, int maxRows)
{
    const cGame* game = SSXApp ? SSXApp->Game : 0;
    return s.phase != kIdle && game ? StandingsNow(game, rows, maxRows) : 0;
}

extern "C" int PcRaceLastResults(PcRaceResultRow* rows, int maxRows, int* race, int* local, PcRaceDesc* desc)
{
    int n = sLast.count < maxRows ? sLast.count : maxRows;
    for (int i = 0; i < n; i++)
        rows[i] = sLast.row[i];
    *race = sLast.race;
    *local = sLast.local;
    *desc = sLast.desc;
    return n;
}

// ---- the hooks ------------------------------------------------------------------------------------------------------

namespace {

/**
 * The descriptor of the race asked for (s.phase kRequested) into the back end (the race and the six rider records,
 * as the debug menu's submit leaves them), the profiles pinned, the pre-race begun: the load can start (race_fe's
 * body; round H2: also PcRaceFrontEndSubmit, the real front end's start of a hub race).
 */
void Submit()
{
    const PcRaceDesc& d = s.desc;
    PcNetTrackLeave();                      // round TN: no Track Packs pick nor location 22 left over
    if (!sPlayersKept) {                    // round RS: the player's own records, before the descriptor's
        memcpy(sOwnPlayers, cBELibrary_playerDB, kPlayerBytes);
        memcpy(sOwnTempPlayers, cBENewPlayerInterface_tempPlayers, kPlayerBytes);
        sPlayersKept = 1;
    }
    cBERaceDB r;
    memset(&r, 0, sizeof r);
    for (int i = 0; i < kPcRaceSlots; i++) {
        r.playerID[i] = d.playerGate[i];
        r.riderID[i] = d.gatePlayer[i];
        cBEPlayerDB p;
        memset(&p, 0, sizeof p);
        const PcRaceSlot& o = d.slot[i];
        memcpy(p.strUserName, o.name, sizeof p.strUserName);
        p.iControllerID = o.controller;
        ((unsigned char*)&p)[0x10] = (unsigned char)o.flags;
        p.cCharacterID = (signed char)o.character;
        p.cCheatCharacterID = (signed char)o.cheatCharacter;
        if (o.cheatCharacter)               // round K7: the online career's chosen cheat character (HUB.md 76)
            HostLog("race", "slot %d rides cheat character %d (character %d)", i, o.cheatCharacter, o.character);
        p.cControlMap = (signed char)o.controlMap;
        p.iCamera = o.camera;
        p.unk_018 = o.aux;
        cBENewPlayerInterface_tempPlayers[i] = p;
        cBELibrary_playerDB[i] = p;
    }
    r.iNumberRiders = d.riders;
    r.iNumberHumans = d.humans;
    r.iNumberMissionRiders = d.mission;
    r.iNumberAI = d.ai;
    r.iLocationIdx = d.track.on ? 0 : d.location;   // round TN: an imported track from the host location (Track Packs')
    r.iRaceTime = d.raceTime;
    r.cGameMode = (signed char)d.gameMode;
    r.cGamePath = (signed char)d.gamePath;
    r.cGameEvent = (signed char)d.gameEvent;
    r.cDifficultyLevel = (signed char)d.difficulty;
    cBENewRaceInterface_newRace = r;
    cBELibrary_raceDB = r;
    cBENewRaceInterface_bIsBamLocation = d.bamLocation;
    if (!PcNetTrackEnter(&d))               // round TN: location 22 from the descriptor's track (checked at the load)
        HostFatal("race", "race %d: the race's imported track %s could not be entered (the line above says why): "
                  "stopped, not racing another course", s.races + 1, d.track.engine);
    PcNetMarathonSubmit(&d);                // round MR: a Marathon run's handler, as the game's restart of a peak event
    if (!sProfilesPinned) {
        memcpy(Table(&sOwnProfiles), cBELibrary_profileLib, kProfileBytes);
        memcpy(sOwnStats, cBEStatInterface_currentStat, sizeof sOwnStats);
        memcpy(sOwnTricks, cBEBAGTInterface_stagedTricks, kTrickBytes);  // round DS
        sOwnRules = cBERules_mRules;
        memcpy(sOwnHighScores, cBELibrary_highScores, kHighScoreBytes);     // round RS: the player's own records
        sHighScoresKept = 1;
        sProfilesPinned = 1;
    }
    memcpy(cBELibrary_profileLib, Table(&sBootProfiles), kProfileBytes);
    PcCtmLoad(&d);                          // round K1: a career segment's records pinned (pc/ctm; off otherwise)
    if (PcCtmWorldOn()) {
        s.costBounded = 1;                  // round K2: a world segment's logs are bounded (the cost, the frames)
        if (!s.costHist)
            s.costHist = (unsigned int*)malloc(kCostBuckets * sizeof *s.costHist);
        if (s.costHist)
            memset(s.costHist, 0, kCostBuckets * sizeof *s.costHist);
        else
            s.costBounded = 0;
    }
    const char* keep = getenv("SSX3_NET_LOG_KEEP");         // a test's window (ticks)
    PcNetLogKeep(!PcCtmWorldOn() ? 0 : keep && atoi(keep) > 0 ? atoi(keep) : kWorldLogKeep);   // (every race: 0 else)
    ApplyLooks(d);                          // round N8: the lobby's looks on the riders' records
    ApplyUbers(d);                          // round DS: the boot's uber tricks, then each human's own
    cBERules_mRules = sBootRules;           // round H3: My Rules as the boot's (every machine alike)
    if (getenv("SSX3_RACE_RECORDS_TEST")) {
        // a test fault (round RS, fork issue #11): the race's top-5 table emptied (a trick event's scores 0, a timed
        // event's the slowest), so the event's end takes a record: the records screen's case; the player's own
        // tables come back at the race's end as always
        tBEHighScore* t = (tBEHighScore*)cBELibrary_getHighScoreTable(d.location, d.gameEvent);
        const int timed = d.gameMode == kGAMEMODE_RACE || d.gameMode == kGAMEMODE_TIMECHALLENGE;
        for (int i = 0; t && i < 5; i++)
            t[i].uiHighScore = timed ? 0x7FFFFFFFu : 0u;
        HostLog("race", "SSX3_RACE_RECORDS_TEST: the race's top-5 table %s", t ? "emptied" : "(none: no table)");
    }
    SetPadHold(d.intro || d.fr.on);                             // round DS1: a free ride or career world too
    PcPreRaceBegin(d.intro && s.local >= 0, d.ctm.on && d.fr.on && s.local >= 0);  // round N3G: the intro's
                                                                                   // presentation online
    if (const char* test = getenv("SSX3_RACE_STATS_TEST")) {
        // a test fault (round N3F): a career's attributes in this process (every byte of the working table N), and
        // with ",keep" the load keeps them until the barrier sets the riders' rows (the control: the state hash's
        // stats groups must tell its first ticks apart)
        memset(cBEStatInterface_currentStat, atoi(test), sizeof sOwnStats);
        if (!strstr(test, ",keep"))
            LoadStats(d.statsMax);
    } else {
        LoadStats(d.statsMax);
    }
    s.phase = kLoading;
    s.races++;
    if (!s.log && getenv("SSX3_RACE_INPUT_LOG")) {
        s.log = fopen(getenv("SSX3_RACE_INPUT_LOG"), "w");
        if (s.log)
            fprintf(s.log, "# SSX 3 race input log: TICK SLOT VALUE=X ... (changed values; pc/net/race.cpp)\n");
    }
    if (s.races == 1) {         // the input files, once per process (every race of the list uses them)
        const char* remote = getenv("SSX3_REMOTE_PAD");
        const char* local = getenv("SSX3_LOCAL_PAD");
        unsigned int others = (1u << kPcRaceSlots) - 1;
        if (s.local >= 0)
            others &= ~(1u << s.local);
        if (remote && *remote)
            LoadInputFile(remote, others);
        if (local && *local && s.local >= 0)
            s.localFromFile = LoadInputFile(local, 1u << s.local);
    }
    if (s.log)
        fprintf(s.log, "# race %d\n", s.races);
}

} // namespace

/**
 * race_fe (cDebugMenuScreen::update): with a race asked for (SSX3_RACE at the first frame, or PcRaceLoad), writes its
 * descriptor into the back end (the race and the six rider records, as the menu's submit leaves them) and returns 1:
 * the menu starts the game as its Start does (a cPreGameLoadScreen).
 * @param menu the debug menu screen (unused)
 * @return 1 to start the game, 0 otherwise
 */
extern "C" int PcHook_race_fe(struct cDebugMenuScreen* menu)
{
    (void)menu;
    BootOnce();
    if (sFrameHook)
        sFrameHook(0);
    if (s.phase != kRequested)
        return 0;
    Submit();
    HostLog("race", "race %d: the back end holds the descriptor; loading", s.races);
    return 1;
}

/**
 * Round H2 (pc/hub/hubrace.cpp): the real front end's start of a race asked for (PcRaceLoad: the online hub's
 * hand-off). With a race requested, writes its descriptor into the back end as race_fe does; the caller then starts
 * the game module as the front end's own Start does (a cPreGameLoadScreen).
 * @return 1 when the descriptor was written (start the game now), 0 when no race is asked for
 */
extern "C" int PcRaceFrontEndSubmit(void)
{
    if (s.phase != kRequested)
        return 0;
    PinBootProfiles("the front end's start");  // (a no-op: race_boot copied them at boot)
    Submit();
    HostLog("race", "race %d: the back end holds the descriptor (the front end's start); loading", s.races);
    return 1;
}

/**
 * race_save_load (cBESaveInterface::loadSaveGame, loadSaveProfile; round N6): the boot's profiles and rules copied
 * before the first save's load writes a career into them.
 */
/**
 * Round N9 (pc_hook.h bolt_db_keep; SESSION.md section 24): while an online race loads, every human's record (its
 * profile, 0 or 1, and its character) keeps its shown bolts in the load's cut of the bolt database, as players 0 and
 * 1's do: humans 2-5 ride characters the cut knew only through the computers' records.
 */
extern "C" void PcHook_bolt_db_keep(int* records, int max, int* count)
{
    *count = 0;
    if (s.phase != kLoading)
        return;
    for (int i = 0; i < s.desc.humans && i < kPcRaceSlots && *count < max; i++) {
        const PcRaceSlot& o = s.desc.slot[i];
        if (o.character >= 0 && o.character < 10)
            records[(*count)++] = (o.flags & 1) << 8 | o.character;
    }
}

extern "C" void PcHook_race_save_load(struct cBESaveInterface* save)
{
    (void)save;
    PinBootProfiles("the first save's load");
}

extern "C" unsigned int PcRaceTablesHash(const char* where)
{
    PinBootProfiles(where);
    return sTablesHash;
}

/**
 * Round LODGE1 (pc/ctm/ctm.cpp PcCtmSwapApply): profile @p p's records changed in a running race (a co-op rider's lodge
 * purchases): the working attributes and the staged uber tricks from them again, as the submit makes them (LoadStats
 * without a stats_max, ApplyUbers). Simulation state on every machine.
 */
extern "C" void PcRaceProfileTables(int p)
{
    if (p < 0 || p > 2)
        return;
    for (int c = 0; c < 10; c++) {
        if (!s.desc.statsMax)
            cBEStatInterface_currentStat[p][c] = cBELibrary_profileLib[p][c].statDB;
        memcpy(Tricks(p, c), cBELibrary_profileLib[p][c].mTrickChoices, kTrickRecordBytes);
    }
}

extern "C" void PcRaceAttributes(int p, int c, int out[7])
{
    typedef char seven_bytes[sizeof(tBEStatDB) == 7 ? 1 : -1];
    const int ok = p >= 0 && p < 3 && c >= 0 && c < 10;
    for (int i = 0; i < 7; i++)
        out[i] = ok ? ((const signed char*)&cBEStatInterface_currentStat[p][c])[i] : -1;
}

/**
 * Round K5 (a test: pc/ctm SSX3_CTM_SAVE_TEST): FNV-1a of every table a race pins and puts back (UnpinProfiles,
 * PinOwnTables): the three profiles' records (each less its bolt map's pointer), the attributes, the uber tricks, the
 * rules, the top-5 tables and the six player records, as they are now.
 */
extern "C" unsigned int PcRaceOwnTablesHashNow(void)
{
    const unsigned char* pr = (const unsigned char*)cBELibrary_profileLib;
    const unsigned int skip = offsetof(cBECharProfileDB, mpBoltsMap), rec = sizeof(cBECharProfileDB);
    unsigned int h = 2166136261u;
    for (unsigned int i = 0; i < kProfileBytes; i++)
        if (i % rec < skip || i % rec >= skip + sizeof(void*))
            h = (h ^ pr[i]) * 16777619u;
    const struct {
        const void* p;
        unsigned int n;
    } more[] = {{cBEStatInterface_currentStat, kStatBytes}, {cBEBAGTInterface_stagedTricks, kTrickBytes},
                {&cBERules_mRules, sizeof cBERules_mRules}, {cBELibrary_highScores, kHighScoreBytes},
                {cBELibrary_playerDB, kPlayerBytes}};
    for (unsigned int k = 0; k < sizeof more / sizeof more[0]; k++)
        for (unsigned int i = 0; i < more[k].n; i++)
            h = (h ^ ((const unsigned char*)more[k].p)[i]) * 16777619u;
    return h;
}

/** race_boot (cSSXApp::startFELoad, every front end's start; round H2): the boot's profiles, at the first. */
extern "C" void PcHook_race_boot(struct cSSXApp* app)
{
    (void)app;
    PinBootProfiles("the first front end's start");
}

namespace {

/**
 * The race's streams from @p seed (race_seed's, and round OL1a's next heat's: the race seed mixed with the heat), in
 * the 2003 online game's order: AIsetseed(AIRandSeed), GMsrand(AIrand()); the per-rider streams from (seed, slot),
 * BXsrand and the cast's stream.
 */
void SeedStreams(unsigned int seed, const char* what)
{
    unsigned int st[6];
    cBxPseudoRng_Seed(st, seed);
    sRoll.on = 0;
    sRoll.cur = -1;
    AIsetseed(st);
    GMsrand(AIrand());
    for (int k = 0; k < kPcRaceSlots; k++)
        cBxPseudoRng_Seed(sRoll.rider[k], seed ^ (0x9E3779B9u * (unsigned int)(k + 1)));
    sRoll.on = s.desc.riderStreams != 0;
    BXsrand(seed ^ 0xB5297A4Du);           // reproducible presentation from the load on (the cast has its own)
    cBxPseudoRng_Seed(sRoll.cast, seed ^ 0x6A09E667u);
    sRoll.castOn = !sCast.off;
    sCast.draws = 0;
    ScrambleBx();
    HostLog("race", "%s: AIRandSeed and BXsrand from 0x%08x, GMsrand(AIrand()), per-rider streams %s, the cast's "
            "stream %s%s", what, seed, sRoll.on ? "on" : "off", sRoll.castOn ? "on" : "off (SSX3_RACE_CAST=0)",
            sCast.scramble ? "; BXrandom scrambled (SSX3_RACE_BX_SCRAMBLE)" : "");
}

} // namespace

/**
 * race_seed (cGame::load, after the offline GMsrand(BXrand())): a descriptor race's streams from its seed, in the
 * 2003 online game's order (cGameComm::syncGame: AIsetseed(AIRandSeed), GMsrand(AIrand())), AIRandSeed being the
 * cBxPseudoRng state of the race seed; then the per-rider streams, seeded from (race seed, slot).
 * @param game the game module being loaded
 */
extern "C" void PcHook_race_seed(struct cGame* game)
{
    (void)game;
    const char* dump = getenv("SSX3_RACE_DUMP");        // tests: the descriptor of every race loaded, offline too
    if (dump && *dump) {
        PcRaceDesc d;
        static char text[4096];
        PcRaceDescribe(&d);
        PcRaceFormat(&d, text, sizeof text);
        FILE* f = fopen(dump, "w");
        if (f) {
            fputs(text, f);
            fclose(f);
        }
    }
    memset(sFrameStreams, 0, sizeof sFrameStreams);    // round G2: no replay frame of an earlier race
    sFrameStreamsNext = 0;
    if (s.phase != kLoading) {
        sRoll.on = 0;                   // an offline load after a descriptor race: the PS2's streams again
        sRoll.castOn = 0;
        return;
    }
    const char* e = getenv("SSX3_RACE_BX_SCRAMBLE");
    sCast.scramble = e && atoi(e) != 0;
    e = getenv("SSX3_RACE_CAST");
    sCast.off = e && atoi(e) == 0;
    ResetScriptPlays();
    SeedStreams(s.desc.seed, "seeds");
}

/**
 * script_cast (cSSXScriptEngine::GetScriptFromCategory's pick, OnStartScript's actor variations): with @p on 1 a cast
 * draw begins, with 0 it ends. The game draws the cast from BXrand, the presentation's stream, which each machine's
 * view, effects and sounds draw per frame (and a reload draws differently), yet the cast poses the riders and so
 * reaches the simulation (RACE.md section 3). In a descriptor race the cast's own stream stands in for BXrandom
 * between the two calls (its state swapped in, and out again); offline, nothing changes.
 * @param on 1 at the draw's start, 0 at its end
 */
extern "C" void PcHook_script_cast(int on)
{
    if (!sRoll.castOn)
        return;
    if (on) {
        if (sCast.depth++ == 0) {
            memcpy(sCast.saved, BXrandom, sizeof sCast.saved);
            memcpy(BXrandom, sRoll.cast, sizeof sRoll.cast);
        }
        return;
    }
    if (sCast.depth <= 0 || --sCast.depth > 0)
        return;
    memcpy(sRoll.cast, BXrandom, sizeof sRoll.cast);
    memcpy(BXrandom, sCast.saved, sizeof sCast.saved);
    if (++sCast.draws <= 20 && !PcRollbackResimulating())
        HostLog("race", "the scripts' cast ran on the race's stream (%u this race, race tick %d)", sCast.draws,
                s.phase == kRunning ? s.curTick : -1);
}

/**
 * replay_frame_save (cReplay::saveFrame, after AIrandom's state is written into the frame): in a descriptor race the
 * per-rider streams and the cast's stream are kept with the frame (round G2), as the frame keeps AIrandom, the
 * stream they stand in for. A frame saved again (its slot reused) replaces its entry. Any race: an imported track's
 * Slopestyle keeps its time limit with the frame (pc/tracks/freestyle.cpp, round T5F5).
 * @param frame the replay frame being saved
 */
extern "C" void PcHook_replay_frame_save(struct cBxReplayFrame* frame)
{
    PcFreestyleFrameSave(frame);       // an imported track's Slopestyle: the time limit with the frame
    if (!sRoll.on && !sRoll.castOn)
        return;
    FrameStreams* e = 0;
    for (int k = 0; k < kFrameStreams && !e; k++)
        if (sFrameStreams[k].frame == frame)
            e = &sFrameStreams[k];
    for (int k = 0; k < kFrameStreams && !e; k++)
        if (!sFrameStreams[k].frame)
            e = &sFrameStreams[k];
    if (!e) {
        e = &sFrameStreams[sFrameStreamsNext];
        sFrameStreamsNext = (sFrameStreamsNext + 1) % kFrameStreams;
    }
    e->frame = frame;
    memcpy(e->rider, sRoll.rider, sizeof e->rider);
    memcpy(e->cast, sRoll.cast, sizeof e->cast);
}

/**
 * replay_frame_restore (cReplay::restoreFrame, after AIsetseed put the frame's AIrandom back): the frame's per-rider
 * streams and cast stream back too (round G2), so the results' replay (and a replay's seek) draws what the race drew
 * from that tick on. A frame this process did not save (none in an offline race) restores nothing more. Any race: an
 * imported track's Slopestyle gets the frame's time limit back (pc/tracks/freestyle.cpp, round T5F5).
 * @param frame the replay frame being restored
 */
extern "C" void PcHook_replay_frame_restore(struct cBxReplayFrame* frame)
{
    RaceTablesIn();                     // round RP1: the frame's back end part (the aggression) into the race's set
    PcFreestyleFrameRestore(frame);
    if (!sRoll.on && !sRoll.castOn)
        return;
    for (int k = 0; k < kFrameStreams; k++) {
        if (sFrameStreams[k].frame == frame) {
            memcpy(sRoll.rider, sFrameStreams[k].rider, sizeof sRoll.rider);
            memcpy(sRoll.cast, sFrameStreams[k].cast, sizeof sRoll.cast);
            return;
        }
    }
}

namespace {

/** Round N7: the replay caches this layer gave the humans past cReplay::InputCache[2] (race_players), by slot. */
struct ExtraCache {
    cPlayer* player;                // the human (0: a free entry)
    cReplayCache* cache;            // its cache, in the game's heap (rolled back with the arena, as the game's two)
};
ExtraCache sExtraCache[kHumans];

/**
 * Round N7 (race_players): every human of a descriptor race records its commands for the results' replay. The game
 * gives each cPlayer a cache in its constructor (cReplay::addCache), two at most (cReplay::InputCache[2], the PS2's two
 * humans): slots 2-5 had none, so the replay played them from their live pads, the local human's included (the
 * user's "follows my rider and it seemingly has no inputs"). Such a human gets one here, as addCache makes it (the
 * game's heap, tag "ReplayCache", the 0x8000-byte command buffer of its constructor); cPlayer::getControlCmd records
 * into it and plays it back through cPlayer::ReplayCache as it does the game's two (cReplayCache::updateControlCmd),
 * replay_caches_move moves it with them and replay_cache_remove frees it with its player. The same on every machine
 * (the server's and each client's heaps).
 */
void AddReplayCaches(cAI* ai)
{
    int added = 0;
    for (int k = 0; k < kHumans; k++) {
        cPlayer* pl = ai->Players[k];
        if (!pl || pl->ReplayCache)
            continue;
        ExtraCache* e = 0;
        for (int j = 0; j < kHumans && !e; j++)
            if (!sExtraCache[j].player)
                e = &sExtraCache[j];
        if (!e)
            break;
        e->player = pl;
        e->cache = new (str_ReplayCache, 0, 0) cReplayCache;
        pl->ReplayCache = e->cache;
        added++;
    }
    if (added)
        HostLog("race", "replay: %d human%s past the game's two input caches given caches of their own", added,
                added == 1 ? "" : "s");
}

} // namespace

/**
 * replay_caches_move (cReplay::rewind, lastFrame, stepFrame, rewindFrame, after the game's two caches moved to
 * PlaybackTick): the caches of race_players move there too, so a replay plays each human's commands from the frame's
 * tick. Nothing offline (no such caches).
 * @param replay the replay
 */
extern "C" void PcHook_replay_caches_move(struct cReplay* replay)
{
    for (int k = 0; k < kHumans; k++)
        if (sExtraCache[k].player)
            sExtraCache[k].cache->moveTo(replay->PlaybackTick);
}

/**
 * replay_cache_remove (cPlayer::~cPlayer, before the game's cReplay::removeCache, which finds only its two): a cache of
 * race_players is freed with its player (cReplayCache::~cReplayCache frees the command buffer), and the player's
 * pointer cleared, so removeCache has nothing to look for.
 * @param player the player being destroyed
 */
extern "C" void PcHook_replay_cache_remove(struct cPlayer* player)
{
    for (int k = 0; k < kHumans; k++) {
        ExtraCache* e = &sExtraCache[k];
        if (e->player != player)
            continue;
        if (player->ReplayCache == e->cache)
            player->ReplayCache = 0;
        delete e->cache;
        e->player = 0;
        e->cache = 0;
    }
}

namespace {

/**
 * Round N10 (SESSION.md section 25): the replay's key frames. cReplay::saveFrame writes the whole race's state (the
 * BE, the game, the AI's riders, the scripts, the crowds, the particles, bucket 1's world objects, the dead bucket,
 * the focus) into one of ten blocks of FrameBlockSize bytes every second, and cReplayFramePtr::write never checks the
 * block's end. The PS2's two humans fit in 0x14000 bytes; six humans' frames measured 44-89 KB (the riders about
 * 33 KB, the world objects 10-38 KB, growing with the riders' spread over the course), so a frame past 0x14000 wrote
 * over the next block of the game's heap: on the race's server (no presentation pool, so the arena's layout differs
 * from the clients') the cFlagManager after the last block, whose vtable it zeroed (cBucketMan::updateBucket's crash).
 */
enum {
    kPs2Humans = 2,                 ///< the humans the game's frame blocks were sized for
    kRaceFrameBlock = 0x28000,      ///< a block of a race with more humans: twice the PS2's 0x14000
    kPs2CacheRuns = 0x1000,         ///< a replay input cache's command runs on the PS2 (0x8000 bytes)
    kRaceCacheRuns = 0x4000,        ///< a descriptor race's: four times as many (0x20000 bytes a human)
    kGrabCount = 15,                ///< kGrabDB's grabs (be/beintbagt.h: retail's table has 15)
};

/** Which of the replay's frames @p frame is (cReplay::Frames), or -1 (another frame pointer: not grown). */
int ReplayFrameIndex(const cReplayFramePtr* frame)
{
    const cGame* game = SSXApp ? SSXApp->Game : 0;
    const cReplay* r = game ? game->Replay : 0;
    for (int i = 0; r && i < r->MaxFrames && i < 16; i++)
        if ((const cReplayFramePtr*)&r->Frames[i] == frame)
            return i;
    return -1;
}

} // namespace

/**
 * replay_frame_blocks (cReplay::init, after the PS2's block size, before the blocks are allocated): a descriptor race
 * with more than two humans gets blocks of kRaceFrameBlock bytes; MaxFrames stays the PS2's ten (the replay keeps as
 * many seconds). The same on every machine of the race (its server and each client). SSX3_REPLAY_FRAME_BLOCK=N (a test
 * option, N >= 4096) sets any descriptor race's blocks to N bytes: a small N makes replay_frame_room grow them.
 * @param replay the replay being set up
 */
extern "C" void PcHook_replay_frame_blocks(struct cReplay* replay)
{
    cReplay* r = replay;
    const char* test = getenv("SSX3_REPLAY_FRAME_BLOCK");     // a test option: blocks of N bytes (the growth's test)
    if (s.phase != kIdle && test && atoi(test) >= 0x1000) {
        r->FrameBlockSize = atoi(test);
        HostLog("race", "replay: SSX3_REPLAY_FRAME_BLOCK: %d frame blocks of %d bytes", r->MaxFrames,
                r->FrameBlockSize);
        return;
    }
    if (s.phase == kIdle || s.desc.humans <= kPs2Humans || r->FrameBlockSize >= kRaceFrameBlock)
        return;
    r->FrameBlockSize = kRaceFrameBlock;
    HostLog("race", "replay: %d frame blocks of %d bytes (%d humans; the PS2's 0x14000 holds two)", r->MaxFrames,
            r->FrameBlockSize, s.desc.humans);
}

/**
 * replay_frame_room (cReplayFramePtr::write, before the copy): when a write would pass the end of a replay frame's
 * block (its usable size in the game's heap), the block grows to twice its size or more (cMemMan_internalResizeBlock,
 * the game's own: a new block, the contents copied, the old one freed; in the arena, so a rollback restores it with
 * the frame) and the frame's pointers move with it. Other frame pointers (the playback manager's save, a loaded
 * replay's blocks) are left alone. Logged at each growth: with replay_frame_blocks' size it should not happen.
 * @param frame the frame written to
 * @param bytes the bytes about to be written
 */
extern "C" void PcHook_replay_frame_room(struct cReplayFramePtr* frame, int bytes)
{
    cReplayFramePtr* f = frame;
    if (!f->Block || bytes <= 0)
        return;
    int index = ReplayFrameIndex(f);
    if (index < 0)
        return;
    // round RX: within the size cReplay::init gave the block (its usable size is that or more) there is room without
    // asking the heap, whose lock (the EE kernel's) took a tenth of a re-simulated tick's update
    unsigned int need = (unsigned int)(f->WriteData - f->Block) + (unsigned int)bytes;
    if (need <= (unsigned int)SSXApp->Game->Replay->FrameBlockSize)
        return;
    MUTEX_lock(cMemMan_m_mutex);
    unsigned int room = cMemMan_internalBlockSize(f->Block);
    MUTEX_unlock(cMemMan_m_mutex);
    if (need <= room)
        return;
    unsigned int grown = room * 2;
    while (grown < need)
        grown *= 2;
    MUTEX_lock(cMemMan_m_mutex);                    // (as the game's resizeBlock, src/mem/memstd.cpp)
    char* block = (char*)cMemMan_internalResizeBlock(f->Block, (int)grown);
    MUTEX_unlock(cMemMan_m_mutex);
    if (!block)
        HostFatal("race", "replay: frame %d's block cannot grow to %u bytes", index, grown);
    f->ReadData = block + (f->ReadData - f->Block);
    f->WriteData = block + (f->WriteData - f->Block);
    f->Block = block;
    HostLog("race", "replay: frame %d's block grown from %u to %u bytes (%u needed; race tick %d)", index, room, grown,
            need, s.phase == kRunning ? s.curTick : -1);
}

/**
 * replay_cache_new (cReplayCache::cReplayCache, round N11; docs/online/SESSION.md section 26): in a descriptor race
 * each human's replay input cache gets a buffer of kRaceCacheRuns command runs (the PS2's kPs2CacheRuns). A run is one
 * command for up to 4,095 ticks: a pad's analog input changes it every few ticks, so the PS2's buffer can fill in a
 * few minutes, and the first full cache of any human ends the whole replay's recording (ReplayError). The same on
 * every machine of the race. Online races offer no replay save (cReplay::writeInput keeps 0x8000 bytes a cache).
 * @param cache the cache being constructed
 * @return 1 when the hook allocated the buffer
 */
extern "C" int PcHook_replay_cache_new(struct cReplayCache* cache)
{
    if (s.phase == kIdle)
        return 0;
    cReplayCache* c = cache;
    c->CmdFrame = (tControlCmd*)PcCacheNew(kRaceCacheRuns * sizeof(tControlCmd), str_CmdFrame, 0, 0);
    return 1;
}

/**
 * replay_cache_add (cReplayCache::addCmdFrame, round N11): a cache whose buffer holds kRaceCacheRuns runs (its block's
 * usable size; replay_cache_new's) appends the run up to that room; when full, the game's own error (the replay's
 * ReplayError, ShowError 180 frames) as addCmdFrame sets it at the PS2's room. Other caches: the game's code.
 * @param cache the cache recorded to
 * @param cmd the command to append (its run count set to 1)
 * @return 1 when the hook handled the append
 */
extern "C" int PcHook_replay_cache_add(struct cReplayCache* cache, union tControlCmd* cmd)
{
    cReplayCache* c = cache;
    if (!c->CmdFrame)
        return 0;
    MUTEX_lock(cMemMan_m_mutex);
    unsigned int room = cMemMan_internalBlockSize(c->CmdFrame) / sizeof(tControlCmd);
    MUTEX_unlock(cMemMan_m_mutex);
    if (room < kRaceCacheRuns)
        return 0;
    if (c->RecordCursor >= kRaceCacheRuns) {
        cReplay* replay = SSXApp->Game->Replay;
        if (!replay->ReplayError)
            HostLog("race", "replay: a human's input cache is full (%d command runs; race tick %d)", kRaceCacheRuns,
                    s.phase == kRunning ? s.curTick : -1);
        replay->ReplayError = 1;
        replay->ShowError = 180;
        return 1;
    }
    c->CmdFrame[c->RecordCursor] = *cmd;
    c->CmdFrame[c->RecordCursor].CruiseCmd.Count = 1;
    c->RecordCursor++;
    return 1;
}

/**
 * grab_id (cSpinControl::update, round N11; docs/online/SESSION.md section 26): the command's GrabID indexes kGrabDB
 * (kGrabCount grabs; -1 is none). A race's commands always hold a valid one; a results' replay whose rider has left
 * the race's path (26.5) reads recorded commands in another state, and their other bits reached kGrabDB[-128 .. 127]:
 * a garbage animation id, then a fault in cRiderAnimBase::play. Such a grab is none; logged once a process.
 * @param rider the rider
 * @param grab the grab read from the command
 */
extern "C" void PcHook_grab_id(struct cRider* rider, int* grab)
{
    static int logged;
    if (*grab >= -1 && *grab < kGrabCount)
        return;
    const cRider* r = rider;
    if (!logged++)
        HostLog("race", "rider %d's command gave grab %d (kGrabDB has %d): no grab (a replay's misread command?)",
                r ? r->mAIIndex : -1, *grab, (int)kGrabCount);
    *grab = -1;
}

/**
 * boost_bar_rider (cSSXAudio::UpdateBoostBar, round N11; docs/online/SESSION.md section 26): the boost meter's
 * charge sound and the uber countdown's beeps loop over riders 0 and 1 (the split screen's humans) and play for those
 * that are local humans. In a descriptor race the local human rides any slot: view 0 is given its rider, and view 1
 * never is (another rider, not local: skipped). Before, a local human in slots 2-5 had neither sound. Round SJ: a
 * race of one rider (a private lobby's solo Jam, or its Race with the AI riders off) has no rider 1, which path 2's
 * loop still reads (a null rider: the race server's crash at load, a client's at the leave after the results, when
 * this file is idle again): in any phase, a missing rider is then one that is no local human (only where the game
 * would crash: an offline path 2 always has both riders).
 * @param view  the loop's index (0 or 1)
 * @param rider the rider the game took (Riders[view]); replaced here
 */
extern "C" void PcHook_boost_bar_rider(int view, struct cRider** rider)
{
    cGame* game = SSXApp->Game;
    cAI* ai = game ? game->AI : 0;
    if (s.phase != kIdle && ai && s.local >= 0 && s.local < kPcRaceSlots) {
        cRider* local = ai->Riders[s.local];
        if (view == 0)
            *rider = local;
        else if (*rider == local)
            *rider = ai->Riders[s.local == 0 ? 1 : 0];
        PcNetWatchSoundBoostBar(view, rider);   // round SS: the watched rider's while spectating (pc/net/watchsound)
    }
    if (!*rider) {      // round SJ: no such rider (the server: no local slot; the leave: idle): no local human
        static long long sNobody[(sizeof(cRider) + sizeof(long long) - 1) / sizeof(long long)];    // (mIsHuman 0)
        *rider = reinterpret_cast<cRider*>(sNobody);
    }
}

/** race_views (cGame::load's views): a descriptor race has one full-screen view. @return 1 for one view */
extern "C" int PcHook_race_views(struct cGame* game)
{
    (void)game;
    if (s.phase == kLoading)
        HostLog("race", "views: one");
    return s.phase == kLoading;
}

/** race_camera (cGame::load, after the views): the view follows the local slot's rider. */
extern "C" void PcHook_race_camera(struct cGame* game)
{
    if (s.phase != kLoading || s.view <= 0 || !game->AI || !game->AI->Players[s.view])
        return;
    cRider* rider = game->AI->Players[s.view];                  // as the 2003 guest did: the cRider base
    cCamera_switchChaseControllerTargetRider(game->ViewMan->PlayerCamera[0], rider);
}

/**
 * race_players (cAI::InitPlayers' end): the humans of the other machines are remote, as the 2003 online game's guest
 * had them (mIsLocal 0: no pad checks, no local sounds; mViewIndex -2: no view); the local one has view 0.
 * @param ai the race's AI
 */
extern "C" void PcHook_race_players(struct cAI* ai)
{
    if (s.phase != kLoading)
        return;
    // InitPlayers sets NumberOfPlayersAllocated after the hook; Players[] holds its humans (null past them).
    int humans = 0;
    for (int k = 0; k < kHumans; k++)
        humans += ai->Players[k] != 0;
    HostLog("race", "players: %d human%s, view slot %d, the other humans remote", humans, humans == 1 ? "" : "s",
            s.view);
    for (int k = 0; k < kHumans; k++) {
        cPlayer* pl = ai->Players[k];
        if (!pl)
            continue;
        if (k == s.view) {
            pl->mViewIndex = 0;
        } else {
            pl->mIsLocal = 0;
            pl->mViewIndex = -2;
        }
    }
    AddReplayCaches(ai);                // round N7: every human's commands for the results' replay
}

/**
 * race_player_input (cAI::InitPlayers, per human, before its input is bound): in a descriptor race the humans past the
 * app's two inputs (cSSXApp::Inputs, InputPads; slots 2-5) get one of their own here, the same on every machine: a
 * released pad, the input map @p map, no pad device (no rumble: cPlayer::vibrationUpdate skips a null Pad). Slots 0
 * and 1 keep the app's, as in the 2003 online game and the 2-human races before N2.
 * Until race_players gives each human its final view (0 local, -2 remote) such a human has view 1, as slot 1 has: the
 * game keeps per-view objects for two views (cGame::SplashManager[2], reset by cRiderHandler::resetRiderFX in
 * cRider::initOnce), and a view >= 0 gets the HUD message bank (cRiderMetrix::linkToRider), so every human's
 * allocations are the same whichever is local.
 * @param player the human's cPlayer
 * @param slot   its slot (its rider index)
 * @param map    cBENewPlayerInterface::getControllerMapping: the app's input map (0 or 1)
 * @return 1 when the human has its input from here
 */
extern "C" int PcHook_race_player_input(struct cPlayer* player, int slot, int map)
{
    if (s.phase != kLoading || slot < kAppInputs || slot >= kHumans)
        return 0;
    SlotInput* si = SlotInputOf(slot);
    memset(&si->pad, 0, sizeof si->pad);
    si->pad.NumButtons = kPcPadValues;
    si->in.Pad = &si->pad;
    si->in.Map = SSXApp->InputMaps[map >= 0 && map < kAppInputs ? map : 0];
    player->Input = &si->in;
    player->Pad = 0;
    player->mViewIndex = kAppInputs - 1;        // view 1 until race_players (see above)
    return 1;
}

/**
 * race_player_rules (cAI::applyPlayerRulesCustom's entry, per human; round N7, docs/online/SESSION.md section 22):
 * the custom rules' per-player records (cBERules::mRules.Bragging, the bragging rights' handicaps: flags, start points,
 * head start) are two, the PS2's humans, and the game reads record @p human for human @p human. Humans 2-5 of a
 * descriptor race read past the table, into My Rules and the characters' default attributes
 * (cBELibrary::statDefault, the next global: each character's id, start levels and maxima): the user's slot 5 started
 * with 84,215,045 points (0x05050505, four start levels of 5) and a full boost meter (StartFullBoost from a maximum of
 * 11), slots 3 and 4 with 185,273,099 and 184,878,341 points at half rate, slot 2 with a start handicap of -84,215,040
 * s. The same on every machine (the race was in sync), so each client showed it. Such a human gets the rules with a
 * record of zeros: no handicap, as the race tables' records 0 and 1 (the boot's) are; the global rules apply as the
 * game applies them. Humans 0 and 1 keep the game's code.
 * @param ai     the race's AI (unused)
 * @param player the human's cPlayer, its metrix just added
 * @param human  its index (its slot)
 * @return 1 when its rules were applied here (a human past the two records)
 */
extern "C" int PcHook_race_player_rules(struct cAI* ai, struct cPlayer* player, int human)
{
    (void)ai;
    const int records = sizeof cBERules_mRules.Bragging / sizeof cBERules_mRules.Bragging[0];
    if (human < records)
        return 0;
    const tBERuleOptionDB* rules = &cBERules_mRules;
    int my = rules->MyRules.Flags;
    cRider* rider = player;
    int boostMode = kBOOST_Normal;          // the record's ExtraLeaky (bit 5) is clear
    if ((my >> 3) & 1)
        boostMode = kBOOST_Off;
    else if (my & 1)
        boostMode = kBOOST_Unlimited;
    rider->mBoostMode = boostMode;
    rider->initBoost();                     // StartFullBoost (bit 3) clear: mBoostMeterStart stays the ctor's
    if ((my >> 4) & 1)
        rider->mBoostSourceMask = 2;
    if ((my >> 1) & 1)                      // NoUberTricks (bit 4) clear: the global rule alone
        rider->setUbersAllowed(1);
    rider->mStartHandicap = cBERules_getMaxDelaySecs();     // cBERules_getPlayerStartDelaySecs with a head start of 0
    const tBENetworkDB* net = &cBENetworkInterface_networkOpt;
    if (net->bIsNetworkGame != 0 && net->bIsRankedGame != 0)
        rider->mStatsIndex = 8;             // (the record's Level1Character, bit 1, is clear)
    rider->mMetrix->setInitialPointsTotal(0);               // HalfPoints (bit 2) clear: the multiplier stays 1
    if (human == records)
        HostLog("race", "rules: human %d and on, past the %d bragging-rights records, get none (records 0 and 1: flags "
                "%#x %#x, points %d %d, head starts %d %d; My Rules %#x)", records, records,
                rules->Bragging[0].Flags, rules->Bragging[1].Flags, rules->Bragging[0].StartingPoints,
                rules->Bragging[1].StartingPoints, rules->Bragging[0].HeadStartSecs, rules->Bragging[1].HeadStartSecs,
                my);
    return 1;
}

/**
 * race_mp_rules (cGMMPRaceHandler::init, the multiplayer race's game mode): a descriptor race takes the AI count of the
 * back end's race, as the 2003 network game did (newRace.iNumberAI, the descriptor's), not the split screen's 4: the
 * load's cGFTrackStartState sets the race's AI riders from the game mode's count (online N humans + 6 - N AI; with 2
 * humans both are 4).
 * @param gm the game mode manager (unused)
 * @return 1 in a descriptor race
 */
extern "C" int PcHook_race_mp_rules(struct cGameModeMan* gm)
{
    (void)gm;
    return s.phase == kLoading;
}

/**
 * race_lineup (cGMMPRaceHandler::init, after the game's line-up; round HL, fork issue #9): in a descriptor race every
 * rider is a different character. The 2003 network race kept only its two players' characters out of the AI riders'
 * shuffle (func_0023B0A8 fills iCharacters[2..9]; cGFEventStartState::gainFocus gives AI rider i iCharacters[humans +
 * i]), so online a third human's character could ride again as an AI rider (a human Elise and an AI Elise). Here
 * each human's entry is the descriptor's character, and each AI slot's the descriptor's (the hub's pick among the
 * characters no human took), unless a rider before it already has that one (an older descriptor's placeholder): then
 * the game's next pick no rider has. A function of the descriptor and the game's seeded shuffle: the same on every
 * machine. The humans' cheat characters stay the game's. Logged once a race.
 * @param gm the game mode manager
 */
extern "C" void PcHook_race_lineup(struct cGameModeMan* gm)
{
    static int sLogged = -1;
    if (s.phase == kIdle || !gm)
        return;
    const PcRaceDesc& d = s.desc;
    const int n = d.riders < kPcRaceSlots ? d.riders : kPcRaceSlots;
    int cand[30], nc = 0;                       // the game's picks for the AI slots first, then the rest, then 0-9
    for (int k = d.humans; k < 10; k++)
        cand[nc++] = gm->iCharacters[k];
    for (int k = 0; k < d.humans && k < 10; k++)
        cand[nc++] = gm->iCharacters[k];
    for (int c = 0; c < 10; c++)
        cand[nc++] = c;
    unsigned int taken = 0;
    for (int i = 0; i < d.humans && i < n; i++)
        if (d.slot[i].character >= 0 && d.slot[i].character < 10)
            taken |= 1u << d.slot[i].character;
    char line[200], why[64] = "", game[48] = "";
    int at = 0, wn = 0;
    for (int i = d.humans, g = 0; i < n && g < (int)sizeof game - 8; i++)   // the game's own picks, for the log
        g += snprintf(game + g, sizeof game - (size_t)g, " %d%s", gm->iCharacters[i],
                      gm->iCharacters[i] >= 0 && gm->iCharacters[i] < 10 && (taken >> gm->iCharacters[i] & 1)
                          ? " (a human's)" : "");
    for (int i = 0; i < n; i++) {
        int c = d.slot[i].character;
        if (i >= d.humans) {
            if (c < 0 || c >= 10 || (taken >> c & 1)) {
                c = -1;
                for (int k = 0; k < nc && c < 0; k++)
                    if (cand[k] >= 0 && cand[k] < 10 && !(taken >> cand[k] & 1))
                        c = cand[k];
                if (c >= 0 && wn < (int)sizeof why - 8)  // (the slots whose descriptor character a rider had)
                    wn += snprintf(why + wn, sizeof why - (size_t)wn, " %d", i);
            }
            if (c < 0)
                continue;                       // (no character left: more than ten riders; never online)
            taken |= 1u << c;
            gm->iCheatCharacters[i] = 0;
        } else if (c < 0 || c >= 10) {
            continue;                           // (a human with no character: the game's entry stays)
        }
        gm->iCharacters[i] = c;
        at += snprintf(line + at, sizeof line - (size_t)at, "%s%d: %d%s", i ? "; " : "", i, c,
                       i >= d.humans ? " AI" : "");
        if (at >= (int)sizeof line)
            at = (int)sizeof line - 1;
    }
    if (sLogged != s.races) {
        sLogged = s.races;
        HostLog("race", "race %d line-up (rider: character): %s; %s%s%s%s", s.races, at ? line : "none",
                wn ? "the game's next free pick for the descriptor's taken characters, slots" : n > d.humans
                    ? "the AI riders' from the descriptor" : "no AI riders", why,
                game[0] ? "; the game's own AI picks:" : "", game);
    }
}

namespace {

/**
 * PcRaceAbort's leave (race_hold): the race is over for this process, the game module ends (cGame_exit) and the front
 * end comes back (a hub race: hook hub_return opens the hub), or SSX3_RACE's next race is asked for.
 * @return 0 (the frame runs on into cGame_exit's end)
 */
int Abandon(struct cGame* game)
{
    s.finished = 1;
    s.leaving = 1;
    UnpinProfiles();
    sHighScoresKept = 0;                    // (put back by UnpinProfiles; the next race keeps them again)
    RestorePlayers("an abort");             // round RS: a reload (a resync) keeps them again
    if (s.phase == kRunning)
        HostLog("race", "race %d aborted after race tick %d: back to the front end", s.races, s.curTick);
    else
        HostLog("race", "race %d aborted at its barrier: back to the front end", s.races);
    s.phase = kRunning;                                         // (the leave's state, as a running race's abort)
    if (sRaceList[0] && RequestNextFromList())
        HostLog("race", "back to the front end for the next race");
    cGame_exit(game, 0);
    return 0;
}

} // namespace

extern "C" void PcHubLoadGameFrame(struct cGame* game);    // pc/hub/hubload.cpp (round LS: the crossfade)

/**
 * race_hold (cGame::update's entry): the load barrier and the intro's end. The barrier is the first frame that starts
 * in PreEvent: until PcRaceStart, every frame is skipped whole (no simulation, no game-flow step). With desc.intro 1
 * the intro ends at the release's frame, before any tick of it runs (the overlay manager's "next overlay", as the 2003
 * online overlay's timeout did): the game runs no AI tick in PreEvent, so a tick index would never come.
 * After the race: the next race of SSX3_RACE's list (back to the front end), or the server's exit.
 * @return 1 to skip the frame
 */
extern "C" int PcHook_race_hold(struct cGame* game)
{
    if (PcFreeCamHold(game))
        return 1;                   // round FCAM: the free camera's freeze (offline only): drawn, not simulated
    if (s.phase == kIdle)
        return 0;
    if (!PcRollbackResimulating() && LeaveAsked(game))
        return 0;                   // round CF: asked in the last frame, which did not reach its end (this hook's 1)
    if (PcReplayViewHold(game))
        return 1;                   // round RP1: the replay viewer's pause, its stop, its end: drawn, not simulated
    PcHubLoadGameFrame(game);       // round LS: the loading screen's crossfade: the race's fade from black not drawn
    PcNetMatchMusicFrame(game);     // round HS: a song held past the local finish ends with the results
    s.skipFrame = 0;
    if (sFrameHook)
        sFrameHook(game);
    if (s.phase == kRunning && !s.finished)
        PcCtmFrame(game);           // round K2: a career world segment's commands and prompts (pc/ctm/world.cpp)
    s.frameNs = HostMonotonicNs();
    if (!s.finished)
        ScrambleBx();
    if (s.skipFrame && s.phase == kRunning && !s.finished) {
        s.skippedFrames++;                                      // the session waits: drawn, not simulated
        return 1;
    }
    if (s.phase == kRunning && !s.finished && PcNetFreeRideHold(game)) {
        s.skippedFrames++;          // round OF1: a free ride's section commit waits for its tick's final inputs
        return 1;
    }
    if (s.phase == kRunning && !s.finished && PcCtmHold(game)) {
        s.skippedFrames++;          // round K2: a career world segment's solo pause (pc/ctm/world.cpp)
        return 1;
    }
    if (s.phase == kRunning && !s.finished && PcNetMatchHold(game)) {
        s.skippedFrames++;          // round OL1a: a heat is over: the card, then the next heat's restart
        return 1;
    }
    if (s.phase == kLoading && PcCtmBodiesHold(game))
        return 1;                   // round HEATBODY: the last heat's computer riders are still in a picture
    if (s.phase == kLoading)
        PcPreRaceLoadFrame(game, s.preTicks);                   // round N3G: the intro's skip
    if (s.phase == kLoading || s.phase == kBarrier)
        PcNetMatchGapFrame(game, s.phase == kLoading);          // round HS: the standings through the next heat's load
    const bool dropBarrier = s.phase == kLoading && game->AI && PcNetDropInBarrier(game);   // round HB (#82)
    if (s.phase == kLoading && (game->mCurrentStateID == kGFSM_PreEvent || dropBarrier) && game->AI) {
        s.phase = kBarrier;
        s.barrierNs = HostMonotonicNs();
        if (dropBarrier)
            s.dropIn = kDropInHelicopter;                       // (a later heat's kDropInLater stays: round HB4)
        if (dropBarrier)
            HostLog("race", "barrier: in the track start, the helicopter's drop (the drop-in's countdown: round HB), "
                    "AI tick %d", game->AI->AITick);
        else
            HostLog("race", "barrier: in PreEvent, AI tick %d", game->AI->AITick);
        char who[160];                                          // round HL (fork issue #9): the riders loaded
        int wn = 0, riders = game->AI->NumberOfRidersAllocated;
        for (int i = 0; i < riders && i < kPcRaceSlots && wn < (int)sizeof who - 16; i++) {
            const cRider* r = game->AI->Riders[i];
            wn += snprintf(who + wn, sizeof who - (size_t)wn, "%s%d: %d", i ? "; " : "", i,
                           r ? (int)cBELibrary_getCharacterID(r->mAIIndex) : -1);
        }
        HostLog("race", "race %d riders at the barrier (rider: character): %s", s.races, wn ? who : "none");
        ApplyStats(game, "the barrier");
        LogWorn(game);                                          // round N9: the parts the riders wear
        if (PcCtmEventOn())
            PcCtmBodiesLog(game);                               // round HEATBODY: the models they have
    }
    if (s.phase == kBarrier && s.abort)
        return Abandon(game);       // round N10: PcRaceAbort during the load (a hub race's lost server): at the barrier
    if (s.phase == kBarrier) {
        // round HT1: an offline race's next heat also waits for the between-heats card's shortest showing (online,
        // the server's START does: pc/net/netgame.cpp)
        const unsigned long long cardDue = PcNetMatchCardDueNs();
        if (!s.started && (!s.autoStart || (cardDue && PlatNetNowNs() < cardDue))) {
            s.heldFrames++;
            PcPreRaceHeldFrame(game);                           // round N3G: the start shown, WAITING FOR PLAYERS
            return 1;
        }
        s.started = 1;
        s.phase = kRunning;
        s.offset = s.offsetPre = s.heatBase - game->AI->AITick;   // round OL1a: a later heat runs on from E + 1
        s.resetTick = 0x7FFFFFFF;
        s.lastAITick = game->AI->AITick;
        HostLog("race", "start: race tick %d = AI tick %d (%llu frames held, %.1f s at the barrier)", s.heatBase,
                game->AI->AITick, s.heldFrames, (HostMonotonicNs() - s.barrierNs) / 1e9);
        PcPreRaceRelease();
    }
    if (s.phase == kRunning && !s.finished && s.desc.intro)
        SetPadHold(PreRaceFlow(game, s.curTick + 1));           // live from the countdown on (a drop-in's: its end)
    else if (s.phase == kRunning && !s.finished)
        SetPadHold(0);          // round DS1: no intro: live from the first shared tick (its inputs go to everyone)
    if (s.phase == kRunning && !s.finished)
        PcNetDropInFrame(game, s.curTick);                      // round HB: the drop-in's beeps (else nothing)
    if (s.phase == kRunning && !s.countdown && game->AI && game->mCurrentStateID >= kGFSM_Gate
        && !(s.dropIn && game->mCurrentStateID == kGFSM_TrackStart)) {     // round HB: not the drop-in's opening
        s.countdown = 1;                                        // the same on every machine (tools/online's check)
        HostLog("race", "countdown: after %d ticks of the pre-race (%d since the load's first tick)", s.preTicks,
                s.loadTicks);
        ApplyStats(game, "the countdown");
        LogPoints(game, "the countdown");
    }
    // round R5C: not after an abort (Abandon: finished, its phase kRunning): an abandoned race's next frames still
    // reach here in PreEvent, and the "next overlay" asked then outlived the race: the process's next race's first
    // overlay update went to it with no overlay (signal 11 in cOVStateManager_gotoNextOverlay at the go), as the
    // ranked loopback's clients did after a match called off at the go
    if (s.phase == kRunning && !s.finished && !s.introEnded && s.desc.intro && game->mCurrentStateID == kGFSM_PreEvent
        && !PcNetFreeRideOn()       // round OF2: a free ride has no pre-event overlay (the next one read a null state)
        && !PcNetMatchStandingsUp(game)) {  // round HS: the "next overlay" must not find the heat standings
        cOVStateManager_mStatus = kOVStatusGotoNext;
        s.introEnded = 1;
        HostLog("race", "intro skipped: the countdown is next (race tick %d)", s.curTick + 1);
        PcNetGlueMusicPreEventDone();   // rounds MA / HB: the event's music after the helicopter (pc/net/netglue)
    }
    if (s.phase == kRunning && !s.abort && !s.finished && AbortDue(s.races, s.curTick))
        s.abort = 1;                                            // SSX3_RACE_ABORT (a test fault)
    if (s.phase == kRunning && s.abort && !s.finished)
        return Abandon(game);                                   // PcRaceAbort: the online client's resync
    if (s.phase == kRunning && game->mCurrentStateID == kGFSM_Finishline)
        s.atFinish = 1;
    if (s.phase == kRunning && !s.finished && s.atFinish
        && (game->mCurrentStateID != kGFSM_Finishline || PcCtmEventOver())) {  // (round K3: a career event's end)
        s.finished = 1;                                         // the flow left the finish line (results, or a restart)
        KeepRaceTables();                                       // round G2: the results' ticks ride on them
        UnpinProfiles();
        HostLog("race", "race %d over after race tick %d (game flow %d); %u casts on the race's stream%s; focus: %d "
                "boxes, %d instances at most", s.races, s.curTick, game->mCurrentStateID, sCast.draws,
                sCast.scramble ? ", BXrandom scrambled" : "", s.boxesMax, s.focusMax);
        if (s.log)
            fflush(s.log);
        PcRaceCrashTest("end", s.curTick);                     // round N10: a test fault (SSX3_NET_SERVER_CRASH)
        PcNetRideLog("the race's end");                         // round R1: the server's riding line, before the
        LogStandings(game);                                     // standings the hub waits for
        PcNetMatchLogResults(s.races);                          // round OL1a: a match's heats and standings
        LogPoints(game, "the race's end");
        LogReplayCaches(game);
    }
    if (s.finished && s.phase == kRunning && !s.abort) {
        if (!PcRollbackResimulating() && LeaveAsked(game))
            return 0;               // round CF: asked in this hook (the host's end, a free ride's): the frame runs on
        if (sRaceList[0] && RequestNextFromList()) {
            HostLog("race", "back to the front end for the next race");
            cGame_exit(game, 0);
        } else if (getenv("SSX3_DEDICATED") || getenv("SSX3_RACE_EXIT")) {
            LogCost();
            HostLog("race", "the race is over: exiting");
            if (s.log)
                fclose(s.log);
            exit(0);
        } else if (!s.leaving && ResultsSeconds() > 0 && PcNetPodiumFrame(game)) {
            // round PO: the podium plays (pc/net/podium.cpp); the results' time-out starts after it
        } else if (!s.leaving && PcReplayViewOn()) {
            // round RP1: a replay's own results card (pc/net/replayview.cpp), not the game's results and menus
            const int act = PcReplayViewRaceEnd(game);
            if (act == 1) {
                PcNetViewerRestart();
                LeaveToMenus(game, "the replay again");     // (the viewer loads it from the front end)
            } else if (act == 2 && PcReplayViewOutcome() >= 0) {
                LeaveToMenus(game, "the replay is left");   // round RP3: the hub's in-process view: back to the hub
            } else if (act == 2) {
                HostLog("race", "the replay is left: exiting");
                exit(0);
            }
        } else if (!s.leaving && s.desc.ctm.on && s.desc.fr.on) {
            // round K5: an online career's world segment has no results: back to the menus (the next segment's
            // hand-off) once the session is over (pc/net's next frame ends it: ClientDone)
            if (!PcNetSessionOn())
                LeaveToMenus(game, "a career world segment's end");
        } else if (!s.leaving && s.desc.ctm.on && PcCtmEventCut()) {
            // round CTMDROP1: a career event cut short (the partner's Quit, the service's end): no results, no half
            // minute on alone: straight to the next segment, saying so
            if (!PcNetSessionOn()) {
                PcHubCtmEventStopped();
                LeaveToMenus(game, "a career event cut short");
            }
        } else if (!s.leaving && ResultsSeconds() > 0) {
            ResultsFrame(game);                                 // round N3D: the results, then the menus
        } else if (!s.leaving) {
            LeaveToMenus(game, "no results: SSX3_RACE_RESULTS=0");  // (the next PcRaceLoad loads from there)
        }
    }
    return 0;
}

/**
 * ai_rider (cAI::update's passes): the rider being updated, for AIrand's per-rider streams (0 after the passes).
 * @param rider the rider, or null
 */
extern "C" void PcHook_ai_rider(struct cRider* rider)
{
    sRoll.cur = rider && sRoll.on ? rider->mAIIndex : -1;
    PcNetMarathonRider(rider);      // round MR: a Marathon rider's own path system in gPaths (null: the game's)
    PcCtmMissionRider(rider);       // round K10: a co-op career's rider's own Big Challenge bank (pc/ctm)
    PcCtmResetTest(rider, 0);       // round K14's test log (SSX3_CTM_RESET_LOG; pc/ctm/world.cpp)
}

/**
 * AIrand (bx/bxrandom.cpp; replaced, host/replaced_functions.txt): the AI's generator. In a descriptor race with
 * per-rider streams, a draw made while rider k is updated comes from rider k's own stream (DESIGN §4.4: one rider's
 * extra draw no longer shifts the others), any other from the shared AIrandom; otherwise AIrandom, as on the PS2.
 * @return the next pseudo-random value
 */
unsigned int AIrand()
{
    if (sRoll.on && sRoll.cur >= 0 && sRoll.cur < kPcRaceSlots)
        return cBxPseudoRng_NextInt(sRoll.rider[sRoll.cur]);
    return cBxPseudoRng_NextInt(AIrandom);
}

/**
 * Round N3G: this machine's device pads (cSSXApp::InputPads) as cSSXApp::preUpdate left them, while a tick runs with
 * them rebuilt as slots' pads. A human slot of ports 0-1 rides the game's own binding (cAI::InitPlayers: Players[k]'s
 * Input is cSSXApp::Inputs[ctrl], whose pad is the device pad the UI reads too), and PcRaceTickInput rebuilds that
 * pad from the slot's samples. Kept so, the tick reads exactly what it read before; but left so after the tick, the
 * next preUpdate took the device's sample against the slot's state: neutral in the pre-race, under the online pause
 * menu (PcNetPauseNeutral) and past the finish, so a held button was a fresh press (and a repeat) on every frame: the
 * user's pause menu that "sends an insane amount of down inputs" (PLAYTEST.md section 13).
 */
struct DevicePads {
    int saved;
    cInputPad pad[kAppInputs];
} sDevice;

extern "C" void PcRaceTickPadsBack(void)
{
    if (!sDevice.saved)
        return;
    sDevice.saved = 0;
    for (int i = 0; i < kAppInputs; i++)
        if (SSXApp->InputPads[i])
            *SSXApp->InputPads[i] = sDevice.pad[i];
}

/**
 * Round G2 (in PcRaceTickPadsBack until round RP1): the player's own profiles and attributes back after a results tick
 * (RaceTablesOut; no-op otherwise). pc/hooks.cpp's tick_end calls it after the state hashes, so a results tick's hash
 * reads the tables the tick ran on; rollback.cpp's update_end again (a replay frame restored in a frame that ran no
 * tick: the player's own are back before the frame ends).
 */
extern "C" void PcRaceTickTablesOut(void)
{
    RaceTablesOut();
}

extern "C" void PcRaceFrameEnd(struct cGame* game)
{
    if (s.phase != kIdle && !PcRollbackResimulating())
        LeaveAsked(game);
}

namespace {

/**
 * Round DR1: SSX3_RACE_BOTS=1 (offline tests: the bot's sweep over the courses): every human slot rides the input bot
 * (pc/net/netglue.cpp PcNetGlueBot: the race server's for a player who is gone), the local one too; each finish logged.
 * Round DR2: SSX3_RACE_IDLE=slot:from:to[,...] (race ticks; to -1: to the end) leaves that slot's pad neutral then.
 */
void TestBots(struct cGame* game, int tick)
{
    static const char* const on = getenv("SSX3_RACE_BOTS");
    static int home;                                    // bit k: slot k's finish is logged
    if (!on || *on != '1' || tick < 0 || PcRollbackResimulating() || PcNetSessionOn())
        return;
    for (int k = 0; k < kHumans && k < game->AI->NumberOfPlayersAllocated; k++) {
        if (PcRaceGetInput(k, tick, 0))
            continue;                                   // the tick's sample is already kept
        PcPadSample smp;
        memset(&smp, 0, sizeof smp);
        const cRider* rd = game->AI->Players[k];
        if (rd->mFinishTime < 0.0f) {
            home &= ~(1 << k);
        } else if (!(home >> k & 1)) {
            home |= 1 << k;
            HostLog("race", "SSX3_RACE_BOTS: slot %d is home, %d ticks after GO (race tick %d)", k, rd->mFinishTick,
                    tick);
        }
        bool idle = false;
        static const char* const spells = getenv("SSX3_RACE_IDLE");
        for (const char* p = spells; p && *p && !idle; p = strchr(p, ',') ? strchr(p, ',') + 1 : 0) {
            int slot, from, to;
            idle = sscanf(p, "%d:%d:%d", &slot, &from, &to) == 3 && slot == k && tick >= from && (to < 0 || tick < to);
        }
        if (!idle)
            PcNetGlueBot(game, rd->mAIIndex, smp.v);
        PcRaceSetInput(k, tick, &smp);
    }
}

} // namespace

extern "C" void PcRaceTickInput(struct cGame* game)
{
    RaceTablesIn();                                             // round G2: a results tick (no-op otherwise)
    if (s.phase >= kLoading && !s.finished)
        ScrambleBx();
    if (s.phase >= kLoading && !s.countdown && game && game->AI)
        s.loadTicks++;                                          // round IS: the openings' length on every machine
    if (s.phase >= kLoading && !s.countdown && game && game->AI
        && (game->AI->CurrentAIState == AIS_Freeride || game->AI->CurrentAIState == AIS_PreRace)
        && ++s.preTicks == 1)                                   // the pre-race's ticks (the countdown's log)
        HostLog("race", "intro: the pre-race's first tick (net clock %.3f s)", PlatNetNowNs() / 1e9);
    if (s.phase != kRunning || s.finished || !game || !game->AI || !InRace(game))
        return;
    cAI* ai = game->AI;
    for (int i = 0; i < kAppInputs; i++)                        // round N3G: put back at the tick's end
        if (SSXApp->InputPads[i])
            sDevice.pad[i] = *SSXApp->InputPads[i];
    sDevice.saved = 1;
    int tick = TickOf(ai);
    s.curTick = tick;
    PcNetDropInTick(game, tick);                                // round HB: the drop-in's countdown and drop
    PcNetMarathonTestBots(game, tick);                          // round MR: SSX3_MARATHON_BOTS (a test switch)
    TestBots(game, tick);                                       // round DR1: SSX3_RACE_BOTS (a test switch)
    PcPadSample raw;
    memset(&raw, 0, sizeof raw);
    // Round N3F: until the countdown every human's pad is neutral, whatever a slot's samples hold (this machine's
    // device is held neutral there: SetPadHold), so the frames between the release and the gate record no press.
    const bool preRace = s.desc.intro && PreRaceFlow(game, tick);
    int pads = 0;                                               // round DR2: the slots with an input, bit k slot k
    const cInputPad* dev = preRace ? 0 : SSXApp->InputPads[0];  // this machine's pad (player 1's port)
    for (int k = 0; dev && k < dev->NumButtons && k < kPcPadValues; k++)
        raw.v[k] = dev->Buttons[k].Value;
    for (int slot = 0; slot < kHumans && slot < ai->NumberOfPlayersAllocated; slot++) {
        cPlayer* pl = ai->Players[slot];
        if (!pl || !pl->Input || !pl->Input->Pad)
            continue;
        PcPadSample smp;
        if (slot == s.local && !At(slot, tick)) {               // the first run of the tick: the pad as it is now
            smp = s.localFromFile ? TrackAt(&s.file[slot], tick) : raw;
            PcRaceSetInput(slot, tick, &smp);
        }
        smp = SampleFor(slot, tick);
        if (preRace)
            memset(&smp, 0, sizeof smp);                        // the pre-race: neutral (above)
        smp.v[kStart] = 0.0f;                                   // no pause menu in a networked race
        // Past the line: neutral, as the 2003 game's stopSyncInput (no menu choice from a pad). Keyed to the slot's
        // rider's own finish (cRider::mFinishTime, simulation state: the same on every machine at this tick), not to
        // the game flow's Finishline, which the results gate moves per machine and a re-simulated frame can enter
        // (online N1C: the hashes parted there, found in N1D's races).
        const cRider* rider = pl;                               // the cRider base
        if (rider->mFinishTime >= 0.0f || PcNetLeaverOut(slot)) // round DR1: a rider the race ended without rides on:
            memset(&smp, 0, sizeof smp);                        // no pad of anyone's past the finish line (no ring)
        if (PcCtmWorldRiderParked(slot))                        // round K12: a parked co-op rider (pc/ctm/world.cpp):
            memset(&smp, 0, sizeof smp);                        // neutral (simulation state: the same everywhere)
        PcCtmWorldStopPad(slot, smp.v, kPcPadValues);           // round COCHAL: a rider a question stops: back only
        for (int k = 0; k < kPcPadValues; k++)
            if (smp.v[k] != 0.0f)
                pads |= 1 << slot;
        cInputPad* pad = pl->Input->Pad;
        int prev = (tick - 1) & (kPadRing - 1), cur = tick & (kPadRing - 1);
        if (s.padTick[slot][prev] == tick - 1) {
            *pad = sRings->pads[slot][prev];
        } else {
            memset(pad, 0, sizeof *pad);                        // the race's first tick: every button released
            pad->NumButtons = kPcPadValues;
        }
        pad->update(kPcPadValues, smp.v);
        sRings->pads[slot][cur] = *pad;
        s.padTick[slot][cur] = tick;
        if (s.log && tick > s.loggedTick)
            LogSample(tick, slot, &smp);
    }
    if (tick > s.loggedTick)
        s.loggedTick = tick;
    PcNetFormatTickBegin(game);                                 // round OM1a: a Showoff's AUTO spells (inert else)
    PcNetLeaverTick(game, tick, pads);                          // round DR1: only gone players' riders out: the end
}

extern "C" void PcRaceTickEnd(struct cGame* game)
{
    if (s.phase == kIdle || !game || !game->AI)
        return;
    const cFocusMan* fm = game->AI->FocusMan;
    if (fm && fm->NumFocusInstances > s.focusMax)
        s.focusMax = fm->NumFocusInstances;
    if (fm && fm->NumBoxes > s.boxesMax)
        s.boxesMax = fm->NumBoxes;
    if (s.phase == kRunning && s.frameNs) {
        if (s.costBounded) {
            const unsigned int ns = (unsigned int)(HostMonotonicNs() - s.frameNs);
            const unsigned int b = ns / kCostBucketNs;
            s.costHist[b < kCostBuckets - 1 ? b : kCostBuckets - 1]++;
            s.costSum += ns;
            s.costMax = ns > s.costMax ? ns : s.costMax;
            s.costSlow += ns >= (unsigned int)kSlowTickNs;
            s.costOver += ns >= (unsigned int)kPeriodNs;
            s.nTicks++;
            if (ns >= (unsigned int)kSlowTickNs && s.slowLogged < kSlowTickLogs) {
                s.slowLogged++;
                HostLog("race", "slow tick: race tick %d took %.3f ms (the cost's tick %d)", s.curTick, ns / 1e6,
                        s.nTicks);
            }
            return;
        }
        if (s.nTicks == s.capTicks) {
            s.capTicks = s.capTicks ? s.capTicks * 2 : 32768;
            s.tickNs = (unsigned int*)realloc(s.tickNs, s.capTicks * sizeof *s.tickNs);
        }
        const unsigned int ns = (unsigned int)(HostMonotonicNs() - s.frameNs);
        s.tickNs[s.nTicks++] = ns;
        if (ns >= (unsigned int)kSlowTickNs && s.slowLogged < kSlowTickLogs) {
            s.slowLogged++;     // round DP: where a race's slow ticks are (the alpha VPS's capacity, ALPHA.md 3.2)
            HostLog("race", "slow tick: race tick %d took %.3f ms (the cost's tick %d)", s.curTick, ns / 1e6, s.nTicks);
        }
    }
}

namespace {

/** Round N4: a tick's rebuilt pads as PcRaceSnapGet keeps them. */
struct SnapPads {
    int tick;
    unsigned int mask;                      // bit slot: pads[slot] is held
    int atFinish;                           // the game flow had reached the finish line (it is in the snapshot too)
    int offset, offsetPre, resetTick, resetSeen, lastAITick;   // the race tick's numbering then (TickOf)
    cInputPad pads[kHumans];
};
typedef char SnapPadsFit[sizeof(SnapPads) <= kPcRaceSnapBytes ? 1 : -1];     // (kPcRaceSnapBytes holds them)

} // namespace

extern "C" int PcRaceSnapGet(int tick, void* buf, int size)
{
    if (s.phase != kRunning || tick < 0 || size < (int)sizeof(SnapPads))
        return 0;
    SnapPads sp;
    memset(&sp, 0, sizeof sp);
    sp.tick = tick;
    sp.atFinish = s.atFinish;
    sp.offset = s.offset;
    sp.offsetPre = s.offsetPre;
    sp.resetTick = s.resetTick;
    sp.resetSeen = s.resetSeen;
    sp.lastAITick = s.lastAITick;
    for (int slot = 0; slot < kHumans; slot++) {
        int r = tick & (kPadRing - 1);
        if (s.padTick[slot][r] != tick)
            continue;                       // (a slot without a player: no pad rebuilt)
        sp.pads[slot] = sRings->pads[slot][r];
        sp.mask |= 1u << slot;
    }
    if (!sp.mask)
        return 0;
    memcpy(buf, &sp, sizeof sp);
    return 1;
}

extern "C" void PcRaceSnapPut(int tick, const void* buf, int size)
{
    SnapPads sp;
    if (s.phase != kRunning || size < (int)sizeof(SnapPads))
        return;
    memcpy(&sp, buf, sizeof sp);
    for (int slot = 0; slot < kHumans; slot++) {
        int r = tick & (kPadRing - 1);
        s.padTick[slot][r] = sp.mask >> slot & 1 ? tick : -1;
        if (sp.mask >> slot & 1)
            sRings->pads[slot][r] = sp.pads[slot];
    }
    const int wasAtFinish = s.atFinish;
    s.curTick = tick;
    s.atFinish = sp.atFinish;
    s.offset = sp.offset;                   // (the countdown's AI tick reset: before or after the snapshot, as then)
    s.offsetPre = sp.offsetPre;
    s.resetTick = sp.resetTick;
    s.resetSeen = sp.resetSeen;
    s.lastAITick = sp.lastAITick;
    HostLog("race", "the state after race tick %d is put back (a snapshot; the game flow at the finish line: %s)", tick,
            sp.atFinish == wasAtFinish ? (wasAtFinish ? "then and now" : "no") : sp.atFinish ? "then, not now"
            : "now, not then");
}
