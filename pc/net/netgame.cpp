// pc/net/netgame.cpp: the online session in the game (rounds N1B, N1C; docs/online/SESSION.md, DESIGN.md 4.1, 4.6,
// 5). Host build only; inert unless SSX3_SERVER or SSX3_CONNECT is set (the classic gate and offline play are
// unchanged).
//
// SSX3_SERVER=[host:]port (with SSX3_RACE=descfile and SSX3_DEDICATED=1): the server. It loads the race itself
// (pc/net/race), answers connects with the descriptor, waits at the load barrier for every human slot's ready,
// announces the start 0.5 s ahead and leaves the barrier then. At each frame's entry it closes the coming tick's input
// frame (each slot's input if it arrived, else the last one; released pads before the race proper; an absent player's
// from the input bot, pc/net/netglue.cpp PcNetGlueBot) and feeds it to the race; every kNetHashEvery ticks it adds its
// state hash and its groups. It never rolls back.
//
// SSX3_CONNECT=host:port: a client. It connects from the debug front end, loads the descriptor it gets in the accept
// (PcRaceLoad with its slot), reports ready at the barrier and leaves it at the server's start minus its lead. At each
// first-run frame's entry it takes the frames that arrived (once per tick); a confirmed input that differs from the
// one used means a rollback: the corrected inputs go to the race's timeline (PcRaceSetInput) and pc/net/rollback
// re-simulates from that tick at this frame's update. Then it quantises its own pad exactly as cInputSync sends it
// (R4) and feeds the decoded sample to its slot, and the newest confirmed input of every other slot (the prediction).
// At each tick's end it sends its inputs, compares hashes on confirmed ticks, confirms ticks to the results gate
// (PcRollbackConfirm) and sets the tick rate (time dilation through the vblank, HostSetVblankRate).
//
// Round N1C (DESIGN 4.6): a frame that would predict past the rollback ring's reach, or (catching up, watching) whose
// tick's frame has not come, holds: the frame hook waits inside, polling, up to 10 ms; then (round N1F) the frame is
// skipped (pc/net/race PcRaceSkipFrame: no tick, no ring point) and its picture drawn from the state as it is, with
// a notice on the performance overlay's row after 0.3 s ("connection lost" when nothing arrives).
// After a drop the client fast-forwards the server's log (the vblank up to 32 times as often, most pictures dropped)
// and takes its rider back at the handover's tick. A desync aborts the race (PcRaceAbort), loads it again and
// fast-forwards. A receive pump thread polls the socket every 2 ms (accurate arrival times, and the keep-alive
// during loads, when the game runs no frame); one recursive lock serialises it with the game's thread.
//
// Options: SSX3_NET_SIM (the conditioner, pc/net/transport.h; cut=MS,cutat=TICK cuts a client's link), SSX3_NET_LOG=N
// (a statistics line every N ticks), SSX3_NET_PAD=file (tests: a scripted client's pad, pc/net/race's input format, in
// place of the device; round SM: SSX3_NET_BOT_PAD=file, the same for a server's input bot, every slot it drives; round
// AP1: without a script, SSX3_TRACK_AUTOPILOT=1's pad in place of the device, AutopilotPad: the development autopilot),
// SSX3_NET_RESUME=file (a client's slot and resume token: written after the accept, read at
// the start, so a restarted process rejoins), SSX3_NET_SPECTATE=1 (watch), SSX3_NET_CAP=N|adaptive (the prediction
// cap), SSX3_NET_RING=N (the rollback ring's depth, default 24), SSX3_NET_PUMP=0 (no receive pump), SSX3_NET_SLOT=N
// (the human slot a client asks for: the launcher's; else the server's next free one), and the test
// faults: SSX3_NET_EXIT_AT=T (a client exits at race tick T without a goodbye: a crash), SSX3_NET_HITCH=T:MS[,T:MS]
// (the client freezes MS ms at tick T), SSX3_NET_DESYNC=T[,T2,T3,T4] (the client moves its rider from tick T on until
// the desync is seen; the Nth tick while the client has seen fewer than N desyncs; round N4B: a tick "f+N" is N ticks
// after the local rider's finish, its first run's; round HD: "h+N" N ticks after a later heat's start),
// SSX3_NET_FORCE_ROLLBACK=lock (round HD: each tick of a heat's lockstep asks for a one-tick rollback),
// SSX3_NET_PAUSE=T:MS[,T:MS] (round N3E: the player opens the pause menu at tick T for MS ms),
// SSX3_NET_TEST_BUILD=HEX / SSX3_NET_TEST_DATA=HEX (the build id / data hash a client sends: the refusal's test),
// SSX3_NET_TEST_TABLES=HEX (round N6: the race tables' hash a client sends, as a save's career would make it),
// SSX3_NET_LOAD_DELAY=MS (round OL3: a slow loader: its load screen and its "loaded" are held until MS after the load
// began; PcNetLoadHold), SSX3_NET_EXIT_HOLD=MS (round OL3b: the exit waits MS ms after the session's teardown, so the
// game's thread runs frames past it, as a slow exit's would; AtExit).
//
// Round SR (notes/online/PLAYTEST.md 43): past the local rider's finish (or SSX3_NET_SPECTATE_FROM's tick) a client
// runs confirmed ticks only (PcNetClient watchFrom: no prediction, so the riders still racing are drawn as the server
// ran them, never corrected), a round trip and a few ticks behind the server. SSX3_NET_FINISH_WATCH=0 turns it off.
// The prediction of another slot's input is its newest confirmed one, but a
// button pressed there is predicted released once the press outlasts the slot's previous press of that button (a tap
// after one tick: PcNetClientInput's TapPredict). SSX3_NET_TAP_PREDICT=0: held, as before.
//
// Round N3A (pc/net/secure.h, docs/online/TOKENS.md): SSX3_NET_KEY_FILE=file (64 hex digits, the key the backend and
// the servers share) makes the server accept connect tokens only and seal every packet; without it the server says
// loudly that it runs plain (LAN / test mode). SSX3_NET_RACE_ID=N (the race id tokens must name; default the
// descriptor's seed) and SSX3_NET_PUBLIC=ip:port (the address tokens must name; default the bind address, or only the
// port when bound to 0.0.0.0). A client with SSX3_NET_TOKEN=file connects with that token (to SSX3_CONNECT, else the
// token's first server). Tools: SSX3_NET_GENKEY=file writes a new key, SSX3_NET_ISSUE="key=FILE,race=N,server=IP:PORT,
// slot=N|spectate,player=N,expire=S,out=FILE" a token (the backend's stand-in); either exits at once. Both sides hash
// the simulation's disc data on a thread before connecting or listening (pc/net/datahash.cpp): the connect carries it
// with the build id, and a mismatch is refused with both values on the client's screen and log.
//
// Round H2 (pc/net/nethub.h): with neither variable set, a process whose online hub talks to a service (online 1,
// online_hub http) boots armed (the frame hook, the presentation pool) and the hub starts a client session at run
// time with race.ready's token (PcNetHubConnect); its connect is pumped by the hub's frames (PcNetHubPoll) until the
// accept asks for the race, which the front end then starts. A failure before the load ends the session (no exit).
//
// Round L4 (pc/net/inputlog.h, docs/online/LEADERBOARDS.md section 12): SSX3_NET_INPUT_LOG=file makes the server
// write the race's input log there (every closed frame, the heats, the host's end, the finish crossings, its state
// hashes; SSX3_NET_EPOCH names the records' epoch in it) at each heat's end and at its exit. SSX3_NET_REPLAY=file
// (with SSX3_RACE = the log's descriptor: tools/online/inputlog_check.py) re-runs a log offline: the server's own
// path with no socket and no client, each tick's frame from the log, the heats started at their barriers, the
// host's end where the log has it, fast (the vblank 32 times as often); every state hash is compared with the log's
// ("[replay] MISMATCH" at the first difference) and the server's usual lines (the crossings, the heats, the
// standings) come out for the tool to compare with the records. A log from another build, data or tables is refused
// ("[replay] REFUSED: ...", exit 6).
//
// Round RP1 (docs/online/REPLAYS.md 5, 12; pc/net/replayview.h): with SSX3_REPLAY_VIEW=1 (the game's `--replay FILE`)
// SSX3_NET_REPLAY's log plays in the game as a replay: a "viewer", the server's input path (each tick's frame from the
// log, the AI from the seed, no socket) with a client's presentation (PcNetIsServer 0: the camera, the HUD, the
// nametags, the heat standings, the sound). The race and its descriptor come from the log (names from
// SSX3_REPLAY_NAMES: names never travel in the log), loaded from the debug front end (SSX3_DEBUGFE) as a client's is;
// any build plays it with the log's data and tables hashes and course. Every 30 ticks it checks: on the log's own
// build the state hash, on another the motion hash (version 2), or for a version 1 log the finish crossings; at a
// real difference the race stops there ("the race changed": pc/net/replayview.cpp's message, exit 7). The log's end
// holds the last picture for the results card; restart loads the race again. Its pace (pause, speed, skip) is
// pc/net/replayview.cpp's. The race server's logs are version 2: a motion hash beside each state hash.
//
// Round SV1 (docs/online/SPECTATORS.md): a client whose accept says spectator (a hub token's slot 0xFF, or
// SSX3_NET_SPECTATE=1's connect in the plain test mode) is a live spectator: it loads the race with a human slot as
// its presented one (SSX3_NET_SPECTATE_SLOT=N, tests; else slot 0), every slot's input from the server's frames (the
// device never read for it: PcRaceTickInput finds each tick's input fed), and pc/net/spectate presents it as the replay
// viewer does (L1 / R1 round every rider from the first tick; the leader at the race's start). It watches near-live
// (a round trip + 3 ticks; SSX3_NET_SPECTATE_LAG=N, tests: N ticks), says which rider it shows (WATCH: the riders'
// eye counts, PcNetWatchers), never rumbles, marks no row of its own in the results, and its pause menu's Quit
// reads Stop Watching. A hub race's spectator that desyncs watches on unchecked (no reload in place).
//
// Round NC (docs/online/SESSION.md section 40): a client coalesces its rollbacks (CoTop / CoDefer: a correction's
// rollback at most every k ticks, k adaptive 1-4 from the measured cost, at most one per drawn picture, and at once
// wherever the confirmed state is needed); SSX3_NET_COALESCE=0 does every correction at once (as before), 1-4 a fixed
// k; SSX3_NET_COALESCE_BUDGET=AVG,MAX (us) the budgets. Past its rider's final finish a client sends neutral input
// (FinishNeutral; SSX3_NET_FINISH_NEUTRAL=0: the pad). The tick's input goes out at the tick's top, after its pad
// sample (SSX3_NET_SEND_EARLY=0: at its end, as before). SSX3_NET_SLOW=US[,FRAME_US] (a test,
// tools/online/load_test.sh) burns US of CPU per simulated tick, FRAME_US more per first run (a slower machine). A
// line every 600 ticks and one for the race: "[net] client: rollbacks, ..." (the level, the rollbacks done and put
// off and why, the work a frame, the depth's parts).
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"
#include "../../host/plat/audioout.h"
#include "../../host/plat/perf.h"
#include "../../host/plat/savefs.h"
#include "../../host/plat/settings.h"
#include "../classic.h"
#include "nethub.h"
#include "procmem.h"
#include "feats.h"
#include "format.h"
#include "freeride.h"
#include "inputlog.h"
#include "leaver.h"
#include "match.h"
#include "replayview.h"
#include "race.h"
#include "rollback.h"
#include "snapjoin.h"
#include "../ctm/world.h"
#include "../ctm/event.h"
#include "../ctm/eventvote.h"
#include "session.h"
#include "statehash.h"
#include "track.h"

extern "C" int PcNetGlueInputsLive(struct cGame* game);        // pc/net/netglue.cpp
extern "C" void PcNetGlueDevicePad(float* v);
extern "C" unsigned long long PcNetGlueHash(struct cGame* game, unsigned int* groups);
extern "C" int PcNetGlueBot(struct cGame* game, int rider, float* v);
extern "C" int PcTracksAutopilotPad(struct cGame* game, int slot, float* v);   // pc/tracks/race.cpp (round AP1)
extern "C" int PcNetGlueRiderFinished(struct cGame* game, int rider);
extern "C" int PcNetGlueRiderSlow(struct cGame* game, int rider, float limit);   // round R1
extern "C" void PcNetGluePerturb(struct cGame* game, int rider);
extern "C" void PcNetGlueDiscard(int on);
extern "C" void PcNetGlueMusicChannels(int* keep);             // round RJ: the music plays on
extern "C" void PcNetGlueMusicHold(int on, int raceTick);       // round AU: and holds its phase
extern "C" int PcNetSpectateFrom(void);                         // pc/net/spectate.cpp
extern "C" uint32_t PcNetDataHash(unsigned long long* bytes);   // pc/net/datahash.cpp
extern "C" int PcNetPauseNeutral(const float* v, int n);       // pc/net/pause.cpp
extern "C" int PcTestCtlPadHeld(void);                         // pc/testctl.cpp (round K15)
extern "C" int PcTestCtlAutopilot(void);
extern "C" int PcTestCtlPad(float* v, int n);
extern "C" volatile int gHostCtlEnd;                            // host/plat/eekernel.c: SSX3_CTL's "end"

namespace {

enum {
    kOff, kServer, kClient,
    kPeriodNs = 16683333,       ///< the NTSC vblank: the game's tick
    kDefaultPort = 7777,
    kRollbackDepth = 24,        ///< the rollback ring's depth (the prediction cap, 15, plus late frames)
    kStartLeadMs = 500,         ///< the server announces the start this far ahead
    kHoldMaxMs = 15000,         ///< a hold gives up after this (the session's own time-out ends a dead link)
    kHoldSliceUs = 10000,       ///< a frame waits this long inside the hook before it is skipped (drawn, no tick)
    kNoticeAfterMs = 300,       ///< a hold this long shows the notice (shorter ones are hitches)
    kSilentMs = 500,            ///< nothing received for this long: the notice says the connection is lost
    kGoneAskMs = 250,           ///< round K16: a hub session's link is lost: the service's news asked this often
    kHeldSettleMs = 1000,       ///< round K15: a hold this long ends with the prediction back at its cap (HeldDeep)
    kEndSilentMs = 1500,        ///< round DC2: at a settled end (EndSettled), a server silent this long has ended
    kFastDrawEvery = 16,        ///< while fast-forwarding, one picture in this many is drawn
    kFailShowMs = 8000,         ///< a refused client shows why this long, then exits
    kReconShowFrames = 30,      ///< round N3E: frames drawn with RECONNECTING... before the picture is held
    kExitCalledOff = 5,         ///< round N5: the server's exit code when the load cap finds no player in the race
    kEmptyLoadMs = 10000,       ///< round CTMPOL1: a career segment every player has left while it loads ends this late
    kHeatWaitMs = 20000,        ///< round OL1a: a later heat starts without a present player this late at its barrier
    kCoverPicMs = 33,           ///< round RJ: under the loading screen, a catch-up draws a picture this often (30 Hz)
    kCoMaxLevel = 4,            ///< round NC: the coalescing's deepest level (a rollback at most every 4 ticks)
    kCoWindow = 600,            ///< round NC: first-run ticks per statistics line
    kCoAvgUs = 3000,            ///< round NC: the rollback work's budget per tick, on average (us; 18% of the tick)
    kCoMaxUs = 7500,            ///< round NC: and in one frame (us; 45% of the tick)
    kSendEarlyDefault = 1,      ///< round NC: SSX3_NET_SEND_EARLY's default (the top: a slow client a tick less deep)
    kCoverHoldMs = 250,         ///< round RJ: the screen's hold after it (pc/hub/hubload.cpp kCrossHoldMs)
    kExitReplayRefused = 6,     ///< round L4: SSX3_NET_REPLAY's log is not this server's (its build, data, tables)
                                ///< (round RP1: a viewer's log that cannot play here)
    kReplayRate = 32            ///< round L4: a replay's vblank rate (the catch-up's)
};

#ifndef SSX3_BUILD_REV
#define SSX3_BUILD_REV "unknown"
#endif

/** The session's state in the game. */
struct Net {
    int mode;
    const char* addr;
    PcNetServer* srv;
    PcNetClient* cli;
    int opened, loaded, announced, started, numSlots;
    uint64_t startNs;
    uint64_t emptyNs;           ///< round CTMPOL1: a career segment not started: when its last player left (0: not empty)
    int anyone;                 ///< round CTMPOL1: a player was in it before the start
    int lastClosed;             ///< server: the newest tick whose frame is closed
    int logKeep;                ///< round K2: the frame logs' window (PcNetLogKeep; 0: the whole race)
    int lastBegun;              ///< client: the newest tick begun (BeginTick)
    int logEvery;
    unsigned int unrollable;    ///< client: rollbacks asked for a tick before the ring (pre-race)
    char desc[kNetMaxDesc];
    struct cGame* game;         ///< server: the game module of the frame being closed (the bot reads it)
    int finished[kNetMaxSlots]; ///< server: each slot's rider crossed the line (logged once)
    int loggedDesync[kNetMaxSlots];
    int resyncing;              ///< client: a desync's reload is under way
    int spectate, ring, pump, exitAt, hitch[4][2], nHitch, desync[4];
    int spectEnv;               ///< round SV1: SSX3_NET_SPECTATE (the plain test mode's spectator connect)
    int liveSlot;               ///< round SV1: SSX3_NET_SPECTATE_SLOT: the slot a spectator presents (-1: slot 0)
    int spectLag;               ///< round SV1: SSX3_NET_SPECTATE_LAG: a spectator's fixed lag in ticks (0: near-live)
    int desyncRel[4];           ///< round N4B: SSX3_NET_DESYNC's "f+N" (N; -1: an absolute tick)
    int desyncHeat[4];          ///< round HD: SSX3_NET_DESYNC's "h+N": N ticks after heat 2's (a later heat's) start
    int ringWait;               ///< the last tick that waited because the ring's reach was about to fall (CatchUpRing)
    int desyncDone;             ///< round N5: the SSX3_NET_DESYNC entries that fired (bit k; a hub's next race: off)
    int localFinish;            ///< client: the race tick its rider was first seen past the line (-1: not yet)
    int gapHeat;                ///< round HT1: client: the heat whose gap has been set up (rate, pictures)
    uint64_t loadNs;            ///< client: when its race's load began (round N5: SSX3_NET_READY_HOLD counts from it)
    int readyHeldSaid;          ///< the hold's log line is out
    int pause[4][2], nPause, pauseStep[4];  ///< round N3E: SSX3_NET_PAUSE (tick, ms) and each one's step (0 .. 2)
    uint64_t pauseNs[4];        ///< when each pause's Start went in
    uint64_t netNs;             ///< round N3E: the last network telemetry window's start (0: none yet)
    uint32_t netSent, netLost, netRecv, netResim;   ///< and the counters at it
    uint16_t netAckIn;
    int netDepth;               ///< the deepest rollback since it (ticks)
    uint32_t netLoss[10][4];    ///< the last 10 windows' sent, lost out, received, expected in (loss over 5 s)
    int netLossAt;
    int recon;                  ///< round N3E: the notice: 0 none, 1 RECONNECTING..., 2 RECONNECTED
    int frozen;                 ///< the game's pictures are dropped: the last one shown (with the notice) stays
    int reconShown;             ///< frames drawn with the notice before the freeze
    uint64_t reconNs;           ///< when the notice began (its pulse; RECONNECTED's pop-out)
    unsigned int frozenFrames;  ///< frames not shown during the freeze under way
    const char* reconWhy;
    unsigned int fastFrames;
    unsigned int tooDeep;       ///< client: pc/net/rollback's count of rollbacks past the ring, as last seen
    uint64_t chainNs[2][2];     ///< the checks' chains (round N3C): ns in the state hash [0] and the folds [1], for
                                ///< first-run [0] and re-simulated [1] ticks
    uint64_t chainMax[2];       ///< the slowest tick's ns (hash and folds), first run and re-simulated
    unsigned int chainN[2];     ///< ticks hashed, first run and re-simulated
    int catchUpRing;            ///< client: PcRollbackCatchUp is set
    int maxReach;               ///< client: the rollback ring's largest reach this race (PcRollbackRingTicks)
    int wantSlot;               ///< client: SSX3_NET_SLOT (-1: any)
    uint64_t holdNs;            ///< client: when the hold under way began (0: none)
    unsigned int holdSkips;     ///< client: frames skipped by the hold under way
    int notice;                 ///< client: the notice shown (0 none, 1 waiting, 2 connection lost)
    uint64_t goneNs;            ///< round K16: client: when the lost link last asked for the service's news
    const char* resumePath;
    int snapRace;               ///< round N4: the race (PcRaceNumber) the snapshot fields below belong to
    int snapSeen;               ///< client: the session's hashGood as last seen (a snapshot is due at a new one)
    int snapPend;               ///< round N4B: that tick, when its snapshot waits for the next frame (-1: none)
    int snapFrom, snapUntil;    ///< client: the last restore's snapshot tick, and the desync tick it recovered from
    pthread_mutex_t mu;         ///< recursive: the game's thread and the receive pump
    pthread_t pumpThread;
    volatile int quit;
    volatile int hashState;     ///< round N3A: the data hash: 0 not begun, 1 on its thread, 2 done
    uint32_t dataHash;
    unsigned long long hashBytes;
    double hashMs;
    pthread_t hashThread;
    uint64_t failNs;            ///< client: when the session failed (the refusal shows, then the process exits)
    char failText[240];
    char refusal[240];          ///< round TN: client: this machine's own refusal of the race (its imported track)
    int armed;                  ///< round H2: booted armed for hub races (nethub.h)
    int hub;                    ///< round H2: this session was started by the hub (PcNetHubConnect)
    int hubFailed;              ///< and it failed before its race loaded (no exit: the hub goes on)
    int hubTokenSet;            ///< hubToken holds the connect token for Open
    int pumpStarted;            ///< the receive pump thread was started (joined before a hub session's reset)
    int finishWatch;            ///< round SR: SSX3_NET_FINISH_WATCH (default 1): past the finish, confirmed ticks only
    int tapAware;               ///< round SR: SSX3_NET_TAP_PREDICT (default 1): the tap-aware prediction
    uint8_t hubToken[kSecTokenBytes];
    char hubAddr[32];
    int heat;                   ///< round OL1a: the heat the session started last (1 after the race's start)
    int heatAnnounced;          ///< server: the next heat's START is out
    uint64_t heatStartNs;       ///< server: its first tick's due time
    uint64_t heatBarrierNs;     ///< server: when its own race reached the next heat's barrier
    int endDone;                ///< the host's end is handled (server: announced; client: taken)
    int endBye;                 ///< server: the host's end between heats was said (the goodbye)
    int endAsked;               ///< client: SSX3_NET_END_AT's request is sent (a test of End match)
    int restartScanned;         ///< round SR1: client: the newest confirmed tick whose frame's flags were read
    int restartAsked;           ///< round SR1: client: SSX3_NET_RESTART_AT's request is sent (a test of Restart)
    int loadHold;               ///< round OL3: client: 1 while the loading screen is held for the go; 2 once left
    uint64_t loadDoneNs;        ///< round OL3: client: when the load was done (the hold's first frame)
    int loadDelaySaid;          ///< round OL3: SSX3_NET_LOAD_DELAY's log line is out
    int forceLock;              ///< round HD: SSX3_NET_FORCE_ROLLBACK=lock (a test: ReadOptions)
    int heatSnap;               ///< round HD: client: a heat's first race tick, its start due as a snapshot (0: none)
    int heatSnapWait;           ///< round HD: frames HeatSnap has waited for the heat's ring
    int cover;                  ///< round RJ: a catch-up behind the loading screen: 0 none, 1 under way, 2 over
    uint64_t coverNs;           ///< when it began (the load's end)
    uint64_t coverPicNs;        ///< its last picture drawn
    uint64_t coverEndNs;        ///< its end (the loading screen's hold, then its dissolve: the sound effects back)
    int coverDraw;              ///< the frame's picture is drawn (decided at its entry, kept for its tick's end)
    unsigned int coverPics, coverFrames;    ///< its pictures drawn, its frames
    int coverQuiet;             ///< after it, until the handover: no RECONNECTING... for the catch-up it covered
    int coverOpt;               ///< SSX3_NET_CATCHUP_COVER (default 1; 0: the presentation before round RJ)
    int coverPicMs;             ///< SSX3_NET_COVER_PIC_MS (default kCoverPicMs; the tests' software back end: more)
    int sfxMuted;               ///< round RJ: the sound effects are muted (PlatAudioMuteEffects)
    int musicCh[3];             ///< the music's channel handles as the mute last had them (PcNetGlueMusicChannels)
    int finishNeutral;          ///< round NC: SSX3_NET_FINISH_NEUTRAL (default 1): past the line, neutral input sent
    int finishTickSeen;         ///< client: the tick whose input FinishNeutral last decided
    int finishOn;               ///< client: its decision (1: the input goes out neutral)
    int finishSaid;             ///< client: the neutral input's log line is out (until the rider races again)
    int finTick[kNetRing];      ///< client: the race tick each ring entry's finYes is of (-1: none)
    unsigned char finYes[kNetRing];     ///< client: the local rider past the line at that tick's end (its newest run)
    unsigned int neutralTicks;  ///< client: ticks whose pad was not neutral and went out neutral (the race)
    int sendEarly;              ///< round NC: SSX3_NET_SEND_EARLY: 1 the tick's input goes out at its top, 0 at its end
    uint64_t sampleNs;          ///< client: the newest pad sample's clock (the send delay's start; 0: sent)
    int sampledTick;            ///< client: the newest tick whose pad was sampled
    int instPend;               ///< round K12c: server: a check tick whose instant hash the next frame's entry takes
    int slowUs, slowFrameUs;    ///< round NC: SSX3_NET_SLOW=US[,FRAME_US] (a test: a slow machine), per tick / frame
    int viewer;                 ///< round RP1: a replay viewer (SSX3_REPLAY_VIEW with SSX3_NET_REPLAY): the server's
                                ///< input path, a client's presentation (PcNetIsServer 0)
} g;
unsigned char sAutoShown[kNetMaxSlots];     ///< round OL4: PcNetSlotOnAuto (each human slot on the server's bot)

/** Round NC's coalesced rollbacks' reasons (CoDefer; the statistics' order). */
enum {
    kCoDue, kCoLock, kCoWatch, kCoGate, kCoCtrl, kCoReach, kCoCap, kCoCost, kCoReasons,
    kCoPutOff = kCoReasons, kCoDropped, kCoOutcomes
};

/** A window's (or the race's) statistics of the coalesced rollbacks. */
struct CoStats {
    unsigned int ticks;                 ///< first-run ticks begun
    unsigned int level[kCoMaxLevel + 1];///< of them, at each level
    unsigned int done, resim;           ///< rollbacks done, ticks they re-simulated
    unsigned int why[kCoOutcomes];      ///< each tick top with a correction pending: done (why) or put off
    unsigned int workN;                 ///< frames that re-simulated, their work (ns, and the largest)
    uint64_t workNs, workMax;
    uint64_t sendNs;                    ///< the send delay (the pad's sample to its send), summed over ticks
    unsigned int sendN;
    double depthSum;                    ///< the pending corrections' depth when first seen
    unsigned int depthN;
    unsigned int neutral;               ///< ticks sent neutral that were not (past the line)
    unsigned int mis, misFinished;      ///< corrections (a slot's frame that differed), those of finished riders
    double rttSum, leadSum;             ///< per tick: the round trip, the lead (ms; rttN / leadN ticks had one)
    unsigned int rttN;
    unsigned int leadN;
    uint64_t ageNs;                     ///< the frames' receipt-to-use wait (the session's st.ageNs over the window)
    unsigned int ageN;
};

/**
 * Round NC (docs/online/SESSION.md 40): rollbacks coalesced. A correction found at a tick's top is put off, to at
 * most every `level` ticks, the earliest pending tick winning; level adapts to the measured cost (CoLevel). Each tick
 * top with a correction pending decides (CoDefer) whether it is done now: it is when due, and always before anything
 * needs the confirmed state (CoDefer's list).
 */
struct Coalesce {
    int opt;                    ///< SSX3_NET_COALESCE: -1 adaptive (default), 0 off (every correction at once, as
                                ///< before NC), 1-4 a fixed level
    int avgUs, maxUs;           ///< SSX3_NET_COALESCE_BUDGET=AVG,MAX (us): the rollback work's budgets
    int level;                  ///< in force: a rollback at most every `level` ticks
    int lastDone;               ///< the tick whose top did the last rollback (-1: none)
    int pend;                   ///< the pending correction's tick as last seen (-1: none)
    int drawn;                  ///< the next frame's picture is drawn (PcNetTickEnd's discard decision)
    double tickNs;              ///< a re-simulated tick's cost (EWMA of consecutive re-simulated tick ends)
    double fixNs;               ///< a rollback's fixed part (EWMA: the restore, before its first tick)
    double depth;               ///< a correction's depth when first seen (EWMA, ticks)
    double rate;                ///< the tick tops that saw a new correction (EWMA, 0 .. 1)
    uint64_t hookNs;            ///< the frame hook's exit in a frame that began a tick (0: none)
    uint64_t lastEndNs;         ///< the newest tick end's clock in that frame's re-simulation
    int resims;                 ///< ticks re-simulated in that frame
    uint32_t seenMis;           ///< the session's mispredicted frames as last seen (a tick top's new correction)
    uint32_t seenSlot[kNetMaxSlots];    ///< the session's misSlot as last seen
    uint64_t ageNs0;            ///< the session's st.ageNs / ageN at the window's start
    uint32_t ageN0;
    CoStats win, race;
} sCo;

/** Round L4 (pc/net/inputlog.h): the server's input log, written (SSX3_NET_INPUT_LOG) or re-run (SSX3_NET_REPLAY). */
struct InputLogState {
    const char* path;           ///< SSX3_NET_INPUT_LOG: where the server writes it (null: nowhere)
    const char* replay;         ///< SSX3_NET_REPLAY: the log this process re-runs (null: a real server or a client)
    PcInputLog rp;              ///< the replay's log
    int heats;                  ///< heats started, and each one's first race tick
    int heatFirst[kPcInputLogHeats];
    int endClosed, endTick;     ///< the host's end as the server took it (PcInputLog's)
    int numFinish;              ///< the finish crossings the server logged
    PcInputLogFinish finish[kPcInputLogFinish];
    int gapWritten;             ///< the heat whose end was written last (the log so far, at each heat's end)
    unsigned int compared, differ;  ///< the replay's state hashes compared with the log's, and those that differ
    int firstBad;               ///< the first race tick whose hash differs (-1: none)
    uint64_t* motion;           ///< round RP1: the server's motion hashes by tick / kNetHashEvery (0: not hashed)
    int motionCap;
    unsigned int motionCompared, motionDiffer;  ///< a replay's motion hashes compared with the log's, and differing
    int anyBuild;               ///< round RP1: SSX3_NET_REPLAY_ANY_BUILD=1 (round RP2's replays check): a log of
                                ///< another build re-runs on this server
    int byMotion;               ///< round RP1: another build's version 2 log: its motion hashes decide (the state
                                ///< hash's differences logged, not a MISMATCH: REPLAYS.md 3.1)
} sLog;

/** Round RP1 (docs/online/REPLAYS.md 5, 12): the replay viewer's race (pc/net/replayview.cpp: its presentation). */
struct ViewState {
    int slot;                   ///< the local slot: the rider the view starts on
    int load;                   ///< the race is to be loaded (again) at the front end's next frame
    int ended;                  ///< the log's last frame is simulated: no tick after it
    int stopTick;               ///< the race changed at this race tick (-1: not)
    int strict;                 ///< the log's own build: its state hashes decide
    int motion;                 ///< another build: the log's motion hashes decide (version 2, the same definition);
                                ///< neither: the finish crossings (a version 1 log)
    int crossSeen;              ///< the re-run's crossings compared with the log's
    unsigned int hashChanged;   ///< state hashes that differed where the motion hash matched (the hash, not the race)
    int fast;                   ///< PcNetViewerFast: the fast-forward under way
    int skipRestarts;           ///< round SR1: the run's first race tick, fast-forwarded to (0: none)
    PcRaceDesc desc;            ///< the race as loaded (the side file's names; a kept board's conversion)
    char why[240];              ///< why the log cannot play here ("": it can)
    int hub;                    ///< round RP3: the online hub's in-process view (PcNetHubReplayOpen .. End)
    int wantSlot;               ///< round RP3: its slot to start on (-1: ViewerSlot's choice), SSX3_REPLAY_SLOT's
    char names[512];            ///< round RP3: its names' file (SSX3_REPLAY_NAMES's), "" for none
    char log[512];              ///< round RP3: its log (sLog.replay points here)
} sView;

/**
 * Round R1 (docs/online/RANKED.md 5.2; logging only, nothing the simulation reads): the server's riding time per
 * human slot in the heat under way, for the hub's XP: ticks the player drove, ticks the server's bot drove, and ticks
 * idle (a run of kRideIdleTicks or more quiet ticks, PcNetRideStill: the pad neutral at any speed, round R2's Q-R16,
 * or unchanged while the rider moves slower than kRideIdleSpeed; a held tuck down a straight is riding), each until
 * the slot's rider crosses the heat's finish line
 * (a Free Ride: to the session's end).
 * One line per heat ("[net] server: heat H riding ..."), from PcNetRideLog: the heat's end, the race's, the host's
 * end of the match, a Free Ride's end, and the session's end when none of those came. Each slot's last field says
 * whether the bot drove its last tick counted (its finish crossing, else the line's tick): away at the end.
 */
struct RideState {
    int heat;                   ///< the heat counted (the session's: 1 ..; 0: none yet)
    int shown;                  ///< round SR1: its match heat, as the line says it (a restart's heat 1 again)
    int logged;                 ///< the heat whose line is out (0: none)
    int lastTick;               ///< the newest race tick counted (the countdown's ticks all have race tick 0)
    unsigned int ride[kNetMaxSlots], bot[kNetMaxSlots], idle[kNetMaxSlots];    ///< ticks, this heat
    unsigned int still[kNetMaxSlots];   ///< the slot's run of quiet ticks (PcNetRideStill)
    unsigned char botEnd[kNetMaxSlots]; ///< the server's bot drove the slot's last tick counted (its finish, or now)
} sRide;

/** Round ACLOG: FeatCount's place: the heat it counts (the session's; 0: none yet) and the newest tick counted. */
struct FeatState {
    int heat, lastTick;
} sFeat;

enum {
    kRideIdleTicks = 1800       ///< round R1: 30 s still before a run counts as idle (RANKED.md 5.2)
};
const float kRideIdleSpeed = 200.0f;    ///< round R1: "barely moving": under 200 units (2 m) a second

/**
 * Round R1: the heat's riding line (sRide), once per heat; a server's only (never a replay's). Under g.mu.
 * @param why what ended the heat (the log's words)
 */
void RideLine(const char* why)
{
    char line[400];
    int n = 0;
    if (!g.srv || sLog.replay || sRide.heat <= 0 || sRide.logged == sRide.heat) {
        return;
    }
    sRide.logged = sRide.heat;
    for (int i = 0; i < g.numSlots && i < kNetMaxSlots && n < (int)sizeof line - 52; i++) {
        n += snprintf(line + n, sizeof line - (size_t)n, "%s%d: %u, %u, %u, %d", i ? "; " : "", i,
                      (unsigned int)(sRide.ride[i] * 1000ull / 60), (unsigned int)(sRide.bot[i] * 1000ull / 60),
                      (unsigned int)(sRide.idle[i] * 1000ull / 60), sRide.botEnd[i]);
    }
    fprintf(stderr, "[net] server: heat %d riding (slot: ride ms, bot ms, idle ms, the bot at the end) to race tick "
            "%d, %s: %s\n", sRide.shown > 0 ? sRide.shown : sRide.heat, sRide.lastTick, why, n ? line : "none");
}

/**
 * Round DR2: rider @p rider's own result, for its finish line's log line ("; time T" in 1/60 s, "; score P" or
 * "; did not finish"): with the server gone before the standings, the hub still has what each rider home rode.
 * @return 1 when it did not finish
 */
int FinishResult(int rider, char* buf, size_t size)
{
    unsigned int value;
    int points, dnf;
    buf[0] = 0;
    if (!PcRaceRiderResult(rider, &value, &points, &dnf)) {
        return 0;
    }
    if (dnf) {
        snprintf(buf, size, "; did not finish");
    } else {
        snprintf(buf, size, "; %s %u", points ? "score" : "time", value);
    }
    return dnf;
}

/**
 * Round R1: race tick @p t's riding time per human slot (sRide; logging only: it reads the closed frame's pads and
 * flags and the riders' speeds, and writes nothing the simulation reads). A slot whose rider has crossed the heat's
 * finish line counts no more; the server's bot (the frame's kNetSlotAuto) counts as the bot's; else the tick is the
 * player's, idle once the slot's run of quiet ticks (PcNetRideStill: a neutral pad, or the same pad with the rider
 * slow) reaches kRideIdleTicks (that run's earlier ticks then move from ride to idle). A new heat logs the last one's
 * line if it is not out yet, then starts again.
 * Under g.mu (PcNetTickEnd).
 */
void RideCount(struct cGame* game, int t)
{
    if (!g.srv || sLog.replay || t <= sRide.lastTick || t > g.srv->lastClosed || !g.srv->log) {
        return;
    }
    if (sRide.heat != g.heat) {
        RideLine("the next heat began");
        memset(&sRide, 0, sizeof sRide);
        sRide.heat = g.heat;
        sRide.shown = PcNetMatchHeat();
    }
    sRide.lastTick = t;
    for (int i = 0; i < g.numSlots && i < kNetMaxSlots; i++) {
        const PcNetFrameRec* f = PcNetServerFrame(g.srv, t);   // (round K2: a trimmed world segment's window)
        if (!f) {
            continue;
        }
        if (g.finished[i] && !PcNetFreeRideOn()) {
            continue;               // (a Free Ride rides on past a finish line: its session's end counts)
        }
        sRide.botEnd[i] = (f->flags[i] & kNetSlotAuto) != 0;
        if (sRide.botEnd[i]) {
            sRide.bot[i]++;
            sRide.still[i] = 0;
            continue;
        }
        const PcNetFrameRec* pf = PcNetServerFrame(g.srv, t - 1);
        const PcNetPad* prev = pf ? &pf->pad[i] : NULL;
        const int same = prev && memcmp(&f->pad[i], prev, sizeof f->pad[i]) == 0;
        sRide.still[i] = PcNetRideStill(sRide.still[i], &f->pad[i], prev,
                                        same && PcNetGlueRiderSlow(game, g.srv->cfg.slotRider[i], kRideIdleSpeed));
        if (sRide.still[i] == kRideIdleTicks) {
            sRide.ride[i] -= kRideIdleTicks - 1;    // the run's earlier ticks were counted as riding
            sRide.idle[i] += kRideIdleTicks;
        } else if (sRide.still[i] > kRideIdleTicks) {
            sRide.idle[i]++;
        } else {
            sRide.ride[i]++;
        }
    }
}

/**
 * Round ACLOG (docs/online/SESSION.md 45; logging only): race tick @p t for the achievements' counters
 * (pc/net/feats.cpp): each human slot's input, whether the bot drove it, whether its rider is past the heat's line. A
 * Free Ride and a career segment are one heat from start to end (a career's rider rides on after an event's line). A
 * re-run counts too (SSX3_NET_REPLAY: the log's frames); a viewer doesn't. Under g.mu (PcNetTickEnd).
 */
void FeatCount(struct cGame* game, int t)
{
    if (!g.srv || g.viewer || t <= sFeat.lastTick) {
        return;
    }
    const int whole = PcNetFreeRideOn() || PcCtmOn();
    const PcNetFrameRec* f = sLog.replay ? (t < sLog.rp.ticks ? &sLog.rp.frames[t] : NULL)
                                         : t <= g.srv->lastClosed && g.srv->log ? PcNetServerFrame(g.srv, t) : NULL;
    if (!f) {
        return;
    }
    if (!sFeat.heat || (!whole && sFeat.heat != g.heat)) {
        PcNetFeatLog(g.numSlots, 1);        // (the last heat's, unless its end logged it)
        sFeat.heat = g.heat;
        PcNetFeatHeat(whole || PcNetMatchHeat() <= 0 ? 1 : PcNetMatchHeat());
    }
    sFeat.lastTick = t;
    for (int i = 0; i < g.numSlots && i < kNetMaxSlots; i++) {
        const int rider = g.srv->cfg.slotRider[i];
        const int over = PcCtmOn() ? PcNetGlueRiderFinished(game, rider) && !PcCtmWorldOn()
                                   : g.finished[i] && !PcNetFreeRideOn();
        PcNetFeatSlot(game, i, rider, &f->pad[i], (f->flags[i] & kNetSlotAuto) != 0, over);
    }
    PcNetFeatTick(g.numSlots, t);
}

/** Round ACLOG: the achievements' lines at an end (RideLine's); a Free Ride's and a career's counts go on. */
void FeatEnd()
{
    if (g.srv && !g.viewer) {
        PcNetFeatLog(g.numSlots, !PcNetFreeRideOn() && !PcCtmOn());
    }
}

/** The build id every connect is checked against: the fork revision the build was made from. */
uint32_t BuildId()
{
    const char* e = getenv("SSX3_NET_TEST_BUILD");
    if (g.mode == kClient && e && *e) {
        return (uint32_t)strtoul(e, NULL, 16);  // the refusal's test
    }
    return PcNetFnv32(SSX3_BUILD_REV, (int)strlen(SSX3_BUILD_REV), 0);
}

/** The data hash's thread: the simulation's disc files, once per run (pc/net/datahash.cpp). */
void* HashThread(void* arg)
{
    uint64_t t0 = PlatNetNowNs();
    const char* e = getenv("SSX3_NET_TEST_DATA");
    (void)arg;
    g.dataHash = PcNetDataHash(&g.hashBytes);
    g.hashMs = (PlatNetNowNs() - t0) / 1e6;
    fprintf(stderr, "[net] data hash %08x: %.1f MB of simulation data in %.0f ms\n", g.dataHash,
            g.hashBytes / 1048576.0, g.hashMs);
    if ((g.mode == kClient || g.armed) && e && *e) {
        g.dataHash = (uint32_t)strtoul(e, NULL, 16);    // the refusal's test (round H3: the hub's header too)
    }
    g.hashState = 2;
    return NULL;
}

} // namespace

/**
 * Round COFLOW: SSX3_SERVER_STANDBY=1 on a race server: it boots before anyone has chosen its race, hashes the disc's
 * simulation files, and waits here (race.cpp's BootOnce, the first front-end frame) for its standard input, holding no
 * port and using no processor time; what it saves the riders is the boot and the hash. The hub (career_sessions.py)
 * writes the lines "NAME=VALUE" (the environment to set; "NAME" alone clears it), then "go", once the race's files are
 * in the folder this server was started with; it reads SSX3_RACE only then. The end of the input without a "go" (the
 * hub let it go, or died) ends the process.
 */
extern "C" void PcNetServerStandby(void)
{
#ifndef _WIN32
    const char* on = getenv("SSX3_SERVER_STANDBY");
    if (g.mode != kServer || !on || *on != '1') {
        return;
    }
    if (g.hashState == 0) {
        HashThread(NULL);
    }
    fprintf(stderr, "[net] server: standby: ready, no port held\n");
    const uint64_t t0 = PlatNetNowNs();
    char line[1024];
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!strcmp(line, "go")) {
            const char* every = getenv("SSX3_NET_LOG");     // (Boot read the waiting server's)
            g.logEvery = every ? atoi(every) : 0;
            fprintf(stderr, "[net] server: standby: taken after %.1f s\n", (PlatNetNowNs() - t0) / 1e9);
            return;
        }
        char* eq = strchr(line, '=');
        if (eq) {
            *eq = 0;
            setenv(line, eq + 1, 1);
        } else if (line[0]) {
            unsetenv(line);
        }
    }
    fprintf(stderr, "[net] server: standby: not needed: it ends\n");
    _exit(0);
#endif
}

namespace {

/** Reads SSX3_NET_KEY_FILE into @p sc (the secure server's keys). @return 1 secure, 0 plain, -1 an error */
int ServerKeys(PcSecServer* sc, const PcNetServerCfg* cfg, uint64_t raceId)
{
    const char* kf = getenv("SSX3_NET_KEY_FILE");
    const char* pub = getenv("SSX3_NET_PUBLIC");
    char a[24];
    if (!kf || !*kf) {
        return 0;
    }
    memset(sc, 0, sizeof *sc);
    if (!PcSecAvailable() || PcSecKeyLoad(kf, sc->key) < 0) {
        fprintf(stderr, "[net] server: SSX3_NET_KEY_FILE: %s\n", PcSecAvailable() ? "no key there (64 hex digits)"
                : "this build has no crypto (tools/pc/fetch_deps.sh: Monocypher)");
        return -1;
    }
    sc->raceId = raceId;
    sc->pub = cfg->bind;
    if (pub && *pub && PlatNetParse(pub, "127.0.0.1", &sc->pub) < 0) {
        fprintf(stderr, "[net] server: SSX3_NET_PUBLIC: bad address '%s'\n", pub);
        return -1;
    }
    sc->portOnly = sc->pub.ip == 0;
    fprintf(stderr, "[net] server: race id %llu; tokens must name %s%s\n", (unsigned long long)raceId,
            PlatNetAddrStr(&sc->pub, a), sc->portOnly ? " (any address: the port only; SSX3_NET_PUBLIC names it)" : "");
    return 1;
}

/** The first descriptor of SSX3_RACE's list, as text, into g.desc. @return 1 when read */
int ReadDescriptor()
{
    char path[512];
    const char* list = getenv("SSX3_RACE");
    const char* comma;
    FILE* f;
    size_t n;
    if (!list || !*list) {
        return 0;
    }
    comma = strchr(list, ',');
    snprintf(path, sizeof path, "%.*s", comma ? (int)(comma - list) : (int)strlen(list), list);
    f = fopen(path, "rb");
    if (!f) {
        return 0;
    }
    n = fread(g.desc, 1, sizeof g.desc - 1, f);
    fclose(f);
    g.desc[n] = 0;
    // round HB (fork issue #82): SSX3_NET_DROPIN=1 on the race server: its descriptor (and so every client's) asks for
    // the drop-in start (race.cpp's own load of the file adds the same; round HB4: 2, "dropin 2"; round DT: 3)
    if (PcRaceDropInEnv() && !strstr(g.desc, "\ndropin ") && n > 0 && n + 11 < sizeof g.desc - 1) {
        memcpy(g.desc + n, "\ndropin 0\n", 11);
        g.desc[n + 8] = (char)('0' + PcRaceDropInEnv());
        n += 10;
    }
    // round GS1b: "sit_start N", the sit-down start (pc/sitstart.cpp; 2 since round GS1c), rides on the descriptor its
    // clients and its input log take (race.cpp's own load of the file adds the same); not for a kept log's re-run
    // (SSX3_NET_REPLAY: the log's own descriptor names its start, none for a log made before: the old starts)
    if (n > 0 && PcRaceSitStartAppend(g.desc, (int)sizeof g.desc - 1) < 0) {
        fprintf(stderr, "[net] server: SSX3_RACE: no room for the descriptor's sit_start line\n");
        return 0;
    }
    // round DR1: "leavers 1", the event that doesn't wait for a player who left (pc/net/leaver.cpp), the same way
    // and "reset_loops 1", an imported course's reset that leads back to itself (pc/tracks/aipath.cpp); round DR2:
    // "finish_clock ...", the time the riders still out have once one is home (pc/net/leaver.cpp)
    if (n > 0 && (PcRaceLeaversAppend(g.desc, (int)sizeof g.desc - 1) < 0
                  || PcRaceResetLoopsAppend(g.desc, (int)sizeof g.desc - 1) < 0
                  || PcRaceFinishClockAppend(g.desc, (int)sizeof g.desc - 1) < 0)) {
        fprintf(stderr, "[net] server: SSX3_RACE: no room for the descriptor's leavers, reset_loops and finish_clock "
                "lines\n");
        return 0;
    }
    n = strlen(g.desc);
    return n > 0 && n < sizeof g.desc - 1;
}

/** One change of a scripted pad (SSX3_NET_PAD): from tick on, slot's value k is v. */
struct PadEvent {
    int tick, slot, k;
    float v;
};

PadEvent* sPadEv;               ///< SSX3_NET_PAD's changes, in file order (ticks ascending)
int sPadCount, sPadNext;
float sPadNow[kNetButtons];     ///< the scripted pad as of the last tick asked

/**
 * Reads SSX3_NET_PAD=file (tests: a scripted client): pc/net/race's input format, "tick slot k=v ...", a value holding
 * until changed (tools: the n1a round's ride2in.py). Each session's Open reads it afresh (round H3: a hub process
 * races again; the last race's list went on from its count with no room, past its end into the heap). Round SM: a
 * server reads SSX3_NET_BOT_PAD the same way, its input bot's script (Bot). @param var the variable (NULL: none, the
 * list cleared) @return 1 when read
 */
int ReadPadScript(const char* var)
{
    const char* path = var ? getenv(var) : NULL;   // NULL: no script (the list cleared)
    char line[512];
    FILE* f = path && *path ? fopen(path, "r") : 0;
    int cap = 0;
    free(sPadEv);
    sPadEv = NULL;
    sPadCount = sPadNext = 0;
    memset(sPadNow, 0, sizeof sPadNow);
    if (!f) {
        return 0;
    }
    while (fgets(line, sizeof line, f)) {
        int tick, slot, used;
        char* p = line;
        if (line[0] == '#' || sscanf(p, "%d %d%n", &tick, &slot, &used) != 2) {
            continue;
        }
        p += used;
        for (;;) {
            int k;
            float v;
            if (sscanf(p, " %d=%f%n", &k, &v, &used) != 2) {
                break;
            }
            p += used;
            if (k < 0 || k >= kNetButtons) {
                continue;
            }
            if (sPadCount == cap) {
                cap = cap ? cap * 2 : 1024;
                sPadEv = (PadEvent*)realloc(sPadEv, (size_t)cap * sizeof(PadEvent));
            }
            sPadEv[sPadCount].tick = tick;
            sPadEv[sPadCount].slot = slot;
            sPadEv[sPadCount].k = k;
            sPadEv[sPadCount].v = v;
            sPadCount++;
        }
    }
    fclose(f);
    fprintf(stderr, "[net] %s: %d changes from %s\n", var, sPadCount, path);
    return 1;
}

/** The scripted pad of slot @p slot at tick @p tick (ticks asked in ascending order). */
void ScriptedPad(int slot, int tick, float* v)
{
    static int sLast = -1;
    if (tick < sLast) {
        sPadNext = 0;               // a resync reloaded the race: the script from its start
        memset(sPadNow, 0, sizeof sPadNow);
    }
    sLast = tick;
    while (sPadNext < sPadCount && sPadEv[sPadNext].tick <= tick) {
        if (sPadEv[sPadNext].slot == slot) {
            sPadNow[sPadEv[sPadNext].k] = sPadEv[sPadNext].v;
        }
        sPadNext++;
    }
    memcpy(v, sPadNow, sizeof sPadNow);
}

/**
 * Round AP1: the development autopilot's pad (SSX3_TRACK_AUTOPILOT, pc/tracks/race.cpp; a release build ignores it) for
 * this client's slot @p slot at tick @p tick, in place of the device pad: the input bot reads the state as the frame
 * finds it (the newest tick, predicted), as a player reads the picture, and its pad is the tick's sample, sent and
 * logged as any. Asked once a tick (the bot's counters count ticks; a frame that ran no tick asks again for the same
 * tick: the same pad). @return 1 when the autopilot holds the pad (@p v: its values), 0 when off or let go
 */
int AutopilotPad(struct cGame* game, int slot, int tick, float* v)
{
    static int sTick = -1, sHeld;
    static float sV[kNetButtons];
    if (tick != sTick) {
        sTick = tick;
        sHeld = PcTracksAutopilotPad(game, slot, sV);
    }
    if (sHeld) {
        memcpy(v, sV, sizeof sV);
    }
    return sHeld;
}

/** Feeds the quantised pad @p p to slot @p slot's tick @p tick of the race's input timeline. */
void Feed(int slot, int tick, const PcNetPad* p)
{
    PcPadSample smp;
    PcNetDecode(p, smp.v);
    PcRaceSetInput(slot, tick, &smp);
}

/** ... and its flags (kNetSlot*) where they are simulation input: a Showoff's bot (round OM1a), a co-op career's
 *  world (round CTMDROP1: the bot, the player's absence). */
void FeedFlags(int slot, int tick, int flags)
{
    PcNetFormatSetAuto(slot, tick, (flags & kNetSlotAuto) != 0);
    PcCtmWorldSetAway(slot, tick, flags);
}

/**
 * The server's input bot (PcNetBotFn) for absent slot @p slot: the glue's, quantised as any input. Round SM (tests,
 * tools/online/view_test.py): with SSX3_NET_BOT_PAD, that script's pad for the slot at @p tick instead.
 */
void Bot(int slot, int tick, PcNetPad* out)
{
    float v[kNetButtons];
    if (sPadEv) {
        ScriptedPad(slot, tick, v);
        PcNetQuantise(v, out);
        return;
    }
    if (PcNetGlueBot(g.game, g.srv->cfg.slotRider[slot], v)) {
        PcNetQuantise(v, out);
    }
}

/** The receive pump: polls every 2 ms (accurate arrival times; the keep-alive while a load runs no frame). */
void* Pump(void* arg)
{
    (void)arg;
    while (!g.quit) {
        PlatNetSleepUs(2000);
        pthread_mutex_lock(&g.mu);
        if (!g.quit && g.srv) {
            PcNetServerPoll(g.srv, PlatNetNowNs());
        } else if (!g.quit && g.cli) {
            PcNetClientPoll(g.cli, PlatNetNowNs());
        }
        pthread_mutex_unlock(&g.mu);
    }
    return NULL;
}

/** Reads SSX3_NET_RESUME's file ("slot token") into the client: a restarted process rejoins its slot. */
void ReadResume(PcNetClient* c)
{
    FILE* f = g.resumePath ? fopen(g.resumePath, "r") : NULL;
    int slot;
    unsigned int token;
    if (f && fscanf(f, "%d %x", &slot, &token) == 2 && slot >= 0 && slot < kNetMaxSlots && token) {
        PcNetClientResume(c, slot, token);
        fprintf(stderr, "[net] client: rejoining slot %d (token %08x from %s)\n", slot, token, g.resumePath);
    }
    if (f) {
        fclose(f);
    }
}

/** Writes the accept's slot and token to SSX3_NET_RESUME's file. */
void WriteResume(const PcNetClient* c)
{
    FILE* f = g.resumePath && c->acc.slot < kNetMaxSlots ? fopen(g.resumePath, "w") : NULL;
    if (f) {
        fprintf(f, "%d %08x\n", c->acc.slot, c->acc.token);
        fclose(f);
    }
}

/**
 * Round K14b: the test switches that change what a race's inputs give and travel in neither its descriptor nor its
 * frames, so its input log names them ("test NAME=value ...") and a re-run without them is not taken for the race
 * (tools/online/inputlog_check.py). A new switch of that kind goes here.
 */
const char* const kTestKnobs[] = {
    "SSX3_CTM_TEST_SCORES", "SSX3_CTM_TEST_SCORES1",    // a career Freestyle heat's points (pc/ctm/event_trick.cpp)
    "SSX3_CTM_TEST_MAXSTATS",                           // a career event's rider at maximum attributes (event.cpp)
    "SSX3_CTM_AWARD_TEST",                              // awards at given ticks (pc/ctm/ctm.cpp)
    "SSX3_RACE_MISS_TEST", "SSX3_RACE_STATS_TEST",      // test faults (pc/net/race.cpp)
    "SSX3_LEAVER_TEST",                                 // players away for given ticks (pc/net/leaver.cpp)
};

/** The set kTestKnobs as "NAME=value ..." into @p out (@p size bytes; blanks in a value as '_'). @return out */
const char* TestKnobs(char* out, int size)
{
    int n = 0;
    out[0] = 0;
    for (size_t i = 0; i < sizeof kTestKnobs / sizeof kTestKnobs[0] && n < size; i++) {
        const char* v = getenv(kTestKnobs[i]);
        if (v && *v) {
            const int from = n;
            n += snprintf(out + n, (size_t)(size - n), "%s%s=%s", n ? " " : "", kTestKnobs[i], v);
            for (int k = from + (from > 0); k < n && k < size && out[k]; k++) {
                out[k] = (unsigned char)out[k] <= ' ' ? '_' : out[k];
            }
        }
    }
    return out;
}

/**
 * Round L4: writes the server's input log (SSX3_NET_INPUT_LOG) as it stands: frames 0 .. the newest closed tick, the
 * hashes, the heats, the host's end and the crossings so far; the descriptor with its player names blank.
 * @param when for the log line
 */
void WriteInputLog(const char* when)
{
    PcNetServer* srv = g.srv;
    PcInputLog L;
    char desc[kNetMaxDesc], err[200];
    const char* ep = getenv("SSX3_NET_EPOCH");
    long bytes = 0;
    if (!sLog.path || sLog.replay || !srv || g.lastClosed < 0) {
        return;
    }
    if (srv->logKeep > 0) {
        static int sSaid;           // round K2: a world segment keeps no replay (its frame log is trimmed)
        if (!sSaid++) {
            fprintf(stderr, "[net] server: no input log (%s): a world segment's frame log is trimmed\n", when);
        }
        return;
    }
    memset(&L, 0, sizeof L);
    snprintf(L.build, sizeof L.build, "%s", SSX3_BUILD_REV);
    snprintf(L.epoch, sizeof L.epoch, "%s", ep && *ep ? ep : "-");
    L.buildId = srv->cfg.buildId;
    L.dataHash = srv->cfg.dataHash;
    L.tablesHash = srv->cfg.tablesHash;
    L.slots = srv->cfg.numSlots;
    L.ticks = g.lastClosed + 1 < srv->logCap ? g.lastClosed + 1 : srv->logCap;
    L.heats = sLog.heats;
    memcpy(L.heatFirst, sLog.heatFirst, sizeof L.heatFirst);
    L.endClosed = sLog.endClosed;
    L.endTick = sLog.endTick;
    L.numFinish = sLog.numFinish;
    memcpy(L.finish, sLog.finish, sizeof L.finish);
    L.hashEvery = kNetHashEvery;
    L.numHashes = g.lastClosed / kNetHashEvery + 1 < srv->hashCap ? g.lastClosed / kNetHashEvery + 1 : srv->hashCap;
    L.hashes = (uint64_t*)calloc((size_t)L.numHashes + 1, sizeof *L.hashes);
    L.motion = (uint64_t*)calloc((size_t)L.numHashes + 1, sizeof *L.motion);  // round RP1: version 2
    L.frames = (PcNetFrameRec*)calloc((size_t)L.ticks + 1, sizeof *L.frames);
    if (!L.hashes || !L.motion || !L.frames || !PcInputLogBlankNames(g.desc, desc, (int)sizeof desc)) {
        fprintf(stderr, "[net] server: the input log (%s): out of memory\n", when);
        free(L.hashes);
        free(L.motion);
        free(L.frames);
        return;
    }
    L.hashVersion = kStateHashVersion;
    L.motionVersion = kMotionHashVersion;
    for (int k = 0; k < L.numHashes; k++) {
        L.hashes[k] = srv->hashHave[k] ? srv->hashLog[k] : 0;
        L.motion[k] = srv->hashHave[k] && k < sLog.motionCap ? sLog.motion[k] : 0;
    }
    for (int t = 0; t < L.ticks; t++) {
        if (srv->log[t].tick == t) {
            L.frames[t] = srv->log[t];
        }
        L.frames[t].tick = t;
    }
    L.desc = desc;
    L.descLen = (int)strlen(desc);
    if (*TestKnobs(L.test, (int)sizeof L.test)) {
        static int sSaid;           // round K14b
        if (!sSaid++) {
            fprintf(stderr, "[net] server: the input log names this race's test knobs (%s): not a run for the boards, "
                    "and a re-run needs them set\n", L.test);
        }
    }
    for (int i = 0; i < L.slots && i < kNetMaxSlots; i++) {
        const unsigned char* car = NULL;            // round K3: a career segment's careers (version 3)
        const int n = PcCtmCareerFile(i, &car);
        if (n > 0) {
            L.careerSlot[L.numCareers] = i;
            L.careerLen[L.numCareers] = n;
            L.career[L.numCareers++] = (unsigned char*)car;
        }
    }
    if (PcInputLogWrite(sLog.path, &L, &bytes, err, (int)sizeof err)) {
        fprintf(stderr, "[net] server: the input log (%s): %d ticks of %d human slot(s), %d heat(s), %d crossing(s), "
                "%d career(s), %ld bytes (the frames raw %ld) in %s\n", when, L.ticks, L.slots, L.heats, L.numFinish,
                L.numCareers, bytes, (long)L.ticks * L.slots * kPcInputLogColumns, sLog.path);
    } else {
        fprintf(stderr, "[net] server: the input log (%s): %s\n", when, err);
    }
    free(L.hashes);
    free(L.motion);
    free(L.frames);
}

/** Round RP1: the server's motion hash of race tick @p t (a check tick), kept for the input log's version 2. */
void MotionKeep(int t, uint64_t m)
{
    const int k = t / kNetHashEvery;
    if (g.srv && g.srv->logKeep > 0) {
        return;                     // round K2: a world segment writes no input log
    }
    if (k >= sLog.motionCap) {
        int cap = sLog.motionCap ? sLog.motionCap : 1024;
        while (cap <= k) {
            cap *= 2;
        }
        uint64_t* p = (uint64_t*)realloc(sLog.motion, (size_t)cap * sizeof *p);
        if (!p) {
            return;                 // (the log then holds 0 there: not hashed)
        }
        memset(p + sLog.motionCap, 0, (size_t)(cap - sLog.motionCap) * sizeof *p);
        sLog.motion = p;
        sLog.motionCap = cap;
    }
    sLog.motion[k] = m;
}

/**
 * Round L4: SSX3_NET_REPLAY's start (the server's Open, its configuration made): reads the log and refuses one from
 * another build, data or tables, or another descriptor than SSX3_RACE's (the process exits, kExitReplayRefused); else
 * the server runs with no socket (g.srv holds the configuration and the slots' bot state only). Round RP1: with
 * SSX3_NET_REPLAY_ANY_BUILD=1 (round RP2's replays check at a release: tools/online/replays_check.py) another build's
 * log re-runs; a version 2 log's motion hashes then decide ("[replay] MISMATCH: the motion hash ..."), a version 1
 * log's state hashes (the checker tells a changed hash from a changed race by the crossings and results).
 */
void ReplayOpen(const PcNetServerCfg* cfg)
{
    PcInputLog* L = &sLog.rp;
    char err[200], why[480];
    const char* any = getenv("SSX3_NET_REPLAY_ANY_BUILD");
    why[0] = 0;
    sLog.anyBuild = any && *any == '1';
    if (!PcInputLogRead(sLog.replay, L, err, (int)sizeof err)) {
        snprintf(why, sizeof why, "%s: %s", sLog.replay, err);
    } else if (L->buildId != cfg->buildId && !sLog.anyBuild) {
        snprintf(why, sizeof why, "the log is from build %s (id %08x); this server is build %s (id %08x)", L->build,
                 L->buildId, SSX3_BUILD_REV, cfg->buildId);
    } else if (L->dataHash != cfg->dataHash) {
        snprintf(why, sizeof why, "the log's simulation data hash is %08x; this server's disc gives %08x (another "
                 "disc, or another data set)", L->dataHash, cfg->dataHash);
    } else if (L->tablesHash != cfg->tablesHash) {
        snprintf(why, sizeof why, "the log's race tables hash is %08x; this server's is %08x", L->tablesHash,
                 cfg->tablesHash);
    } else if (strcmp(L->desc, g.desc) != 0) {
        snprintf(why, sizeof why, "SSX3_RACE is not the log's descriptor (tools/online/inputlog_check.py writes it)");
    } else if (L->slots != cfg->numSlots || L->hashEvery != kNetHashEvery) {
        snprintf(why, sizeof why, "the log has %d human slot(s) and a hash every %d ticks; the descriptor %d, this "
                 "server %d", L->slots, L->hashEvery, cfg->numSlots, kNetHashEvery);
    }
    if (why[0]) {
        fprintf(stderr, "[replay] REFUSED: %s\n", why);
        fflush(stderr);
        _exit(kExitReplayRefused);
    }
    g.srv = (PcNetServer*)calloc(1, sizeof(PcNetServer));
    if (!g.srv) {
        fprintf(stderr, "[replay] out of memory\n");
        _exit(4);
    }
    g.srv->cfg = *cfg;
    g.srv->lastClosed = g.srv->endTick = -1;
    sLog.firstBad = -1;
    g.pump = 0;
    PcRollbackGateOnly();           // the server's results gate (finish + 32), as Open's
    fprintf(stderr, "[replay] %s: %d ticks of %d human slot(s), %d heat(s), %d crossing(s), %d hashes, %d career(s); "
            "build %s, data %08x, epoch %s\n", sLog.replay, L->ticks, L->slots, L->heats, L->numFinish, L->numHashes,
            L->numCareers, L->build, L->dataHash, L->epoch);
    char knobs[sizeof L->test];
    if (strcmp(L->test, TestKnobs(knobs, (int)sizeof knobs)) != 0) {     // round K14b
        fprintf(stderr, "[replay] TEST KNOBS: the race rode with %s; this re-run has %s: another race, a difference is "
                "the knobs'\n", L->test[0] ? L->test : "none", knobs[0] ? knobs : "none");
    }
    if (L->buildId != cfg->buildId) {
        sLog.byMotion = L->motion && L->motionVersion == kMotionHashVersion;
        fprintf(stderr, "[replay] another build's log (SSX3_NET_REPLAY_ANY_BUILD; this server is build %s): %s\n",
                SSX3_BUILD_REV, sLog.byMotion ? "the motion hash decides"
                : "the state hash (no motion hash of this version in the log: version 1, or another definition)");
    }
}

/**
 * Round RP1: the side file's names (SSX3_REPLAY_NAMES: lines "name <slot> <text>", the descriptor's own form; names
 * never travel in the log) after the log's descriptor in g.desc. @return the names taken
 */
int ViewerNames()
{
    const char* path = sView.hub ? sView.names : getenv("SSX3_REPLAY_NAMES");    // (round RP3: the hub's view)
    FILE* f = path && *path ? (FILE*)SaveFsOpen(path, "rb") : NULL;    // (UTF-8 on Windows too)
    char line[160];
    int n = (int)strlen(g.desc), taken = 0;
    if (!f) {
        if (path && *path) {
            fprintf(stderr, "[replay] the names' file %s cannot be read: the riders go by their slots\n", path);
        }
        return 0;
    }
    if (n > 0 && g.desc[n - 1] != '\n' && n + 1 < (int)sizeof g.desc) {
        g.desc[n++] = '\n';
        g.desc[n] = 0;
    }
    while (fgets(line, sizeof line, f)) {
        int slot, m = 0;
        line[strcspn(line, "\r\n")] = 0;
        if (sscanf(line, "name %d %n", &slot, &m) != 1 || m <= 0 || slot < 0 || slot >= kNetMaxSlots || !line[m]) {
            continue;
        }
        const int w = snprintf(g.desc + n, sizeof g.desc - (size_t)n, "name %d %.12s\n", slot, line + m);
        if (w <= 0 || n + w >= (int)sizeof g.desc) {
            g.desc[n] = 0;
            break;
        }
        n += w;
        taken++;
    }
    fclose(f);
    return taken;
}

/**
 * Round RP1: the slot the view starts on: SSX3_REPLAY_SLOT, else the human slot whose player (not the bot) crossed
 * the finish line first in the log, else the first one a player drove, else 0.
 */
int ViewerSlot(const PcInputLog* L, int humans)
{
    const char* e = getenv("SSX3_REPLAY_SLOT");
    if (sView.hub) {                // round RP3: the hub's view names its slot (or none)
        e = NULL;
        if (sView.wantSlot >= 0 && sView.wantSlot < humans) {
            return sView.wantSlot;
        }
    }
    if (e && *e && atoi(e) >= 0 && atoi(e) < humans) {
        return atoi(e);
    }
    for (int i = 0; i < L->numFinish; i++) {
        if (!L->finish[i].bot && L->finish[i].slot >= 0 && L->finish[i].slot < humans) {
            return L->finish[i].slot;
        }
    }
    for (int i = 0; i < humans && i < L->slots; i++) {
        for (int t = 0; t < L->ticks; t += 30) {
            if (!(L->frames[t].flags[i] & kNetSlotAuto)) {
                return i;
            }
        }
    }
    return 0;
}

/**
 * Round RP1: a viewer's start (Open's, after the data hash): reads the log and makes the race from it: its descriptor
 * with the side file's names, its course here (or one re-running the log's races: PcNetTrackReplayKept), the
 * slot the view starts on, and what checks it (ViewState). A log that cannot play here (unreadable, another disc's
 * data, other race tables, a descriptor this build refuses, a course not here) is refused: the reason logged, the
 * process exits (kExitReplayRefused). Round RP3: the hub's in-process view (its page checks the build and the course
 * before it starts one) is refused without an exit: the session ends, the reason for the hub (PcNetHubFailText).
 * The race loads at the front end's next frame (ReplayFrame).
 */
int ViewerOpen()
{
    PcInputLog* L = &sLog.rp;
    PcRaceDesc d;
    char err[200];
    char* why = sView.why;
    const int whySize = (int)sizeof sView.why;
    const unsigned int tables = PcRaceTablesHash("the replay's open");
    int names = 0;
    why[0] = 0;
    sView.stopTick = -1;
    sLog.firstBad = -1;
    if (!PcInputLogRead(sLog.replay, L, err, (int)sizeof err)) {
        snprintf(why, (size_t)whySize, "%s: %s", sLog.replay, err);
    } else if (L->dataHash != g.dataHash) {
        snprintf(why, (size_t)whySize, "the log's simulation data hash is %08x; this disc gives %08x (another disc, "
                 "or another data set)", L->dataHash, g.dataHash);
    } else if (L->tablesHash != tables) {
        snprintf(why, (size_t)whySize, "the log's race tables hash is %08x; this build's is %08x: the race changed "
                 "since build %s", L->tablesHash, tables, L->build);
    } else {
        snprintf(g.desc, sizeof g.desc, "%s", L->desc);
        names = ViewerNames();
        if (!PcRaceParse(g.desc, &d, err, (int)sizeof err)) {
            snprintf(why, (size_t)whySize, "the log's descriptor: %s", err);
        } else if (L->slots != d.humans || L->hashEvery != kNetHashEvery) {
            snprintf(why, (size_t)whySize, "the log has %d human slot(s) and a hash every %d ticks; its descriptor %d, "
                     "this build %d", L->slots, L->hashEvery, d.humans, kNetHashEvery);
        } else if (d.track.on && !PcNetTrackReady(&d.track, why, whySize)) {
            char kept[300];
            if (PcNetTrackReplayKept(&d.track, kept, (int)sizeof kept)) {
                fprintf(stderr, "[replay] %s\n", kept);
                why[0] = 0;         // round RH1: this conversion re-runs the log's races identically (REPLAYS_KEPT)
            }
        }
    }
    if (why[0]) {
        fprintf(stderr, "[replay] REFUSED: %s\n", why);
        fflush(stderr);
        if (!sView.hub) {
            exit(kExitReplayRefused);
        }
        PcInputLogFree(L);          // round RP3: the hub's view: no exit; the hub says why
        snprintf(g.failText, sizeof g.failText, "%s", why);
        g.hubFailed = 1;
        g.mode = kOff;
        return 0;
    }
    sView.desc = d;
    sView.slot = ViewerSlot(L, d.humans);
    sView.strict = L->buildId == BuildId();
    sView.motion = !sView.strict && L->motion && L->motionVersion == kMotionHashVersion;
    sLog.byMotion = sView.motion;
    sView.load = 1;
    g.numSlots = d.humans;
    g.srv = (PcNetServer*)calloc(1, sizeof(PcNetServer));
    if (!g.srv) {
        fprintf(stderr, "[replay] out of memory\n");
        exit(4);
    }
    g.srv->cfg.numSlots = d.humans;
    for (int i = 0; i < d.humans && i < kNetMaxSlots; i++) {
        g.srv->cfg.slotRider[i] = (uint8_t)i;
    }
    g.srv->cfg.buildId = BuildId();
    g.srv->cfg.dataHash = g.dataHash;
    g.srv->cfg.tablesHash = tables;
    g.srv->cfg.desc = g.desc;
    g.srv->lastClosed = g.srv->endTick = -1;
    g.lastClosed = g.lastBegun = -1;
    g.pump = 0;
    PcRollbackGateOnly();           // the server's results gate (finish + 32), as Open's
    fprintf(stderr, "[replay] viewer: %s: version %d, %d ticks of %d human slot(s), %d heat(s), %d crossing(s), %d "
            "hashes; build %s (this build %s); checked by %s; %d name(s); the view starts on slot %d\n", sLog.replay,
            L->version, L->ticks, L->slots, L->heats, L->numFinish, L->numHashes, L->build, SSX3_BUILD_REV,
            sView.strict ? "the state hash (the log's own build)" : sView.motion ? "the motion hash (another build)"
            : "the finish crossings (another build, a version 1 log)", names, sView.slot);
    return 1;
}

void SfxMute(int on, const char* why);  // below

/** PcNetViewerFast's change, under g.mu (round SR1: ReplayFrame's skip of a restart's abandoned attempts too). */
void ViewerFast(int on)
{
    if (!g.viewer || on == sView.fast) {
        return;
    }
    sView.fast = on;
    HostSetVblankRate(on ? (double)kReplayRate : (double)PcReplayViewRate());
    PcNetGlueDiscard(on ? 2 : 0);   // (2: pc/ui's pictures alone: the viewer's own)
    SfxMute(on, on ? "the replay's skip" : "the skip's end");
    fprintf(stderr, "[replay] viewer: %s at race tick %d\n", on ? "fast-forward (the skip)" : "the skip ends",
            PcRaceTick());
}

/**
 * Round SR1 (docs/online/MODES_ONLINE.md section 28): slot @p slot's flags in race tick @p t's closed frame: a granted
 * restart (kNetSlotRestart) ends the attempt at t + kPcMatchCommitTicks on this machine (the server, a re-run, the
 * replay's viewer, a client: RestartScan).
 */
void RestartSeen(int flags, int slot, int t, const char* who)
{
    if (flags < 0 || !(flags & kNetSlotRestart)) {
        return;
    }
    char why[80];
    if (slot >= 0) {
        snprintf(why, sizeof why, "%s, slot %d's Restart at race tick %d", who, slot, t);
    } else {
        snprintf(why, sizeof why, "%s, a Restart at race tick %d", who, t);
    }
    if (PcRaceTick() >= t + kPcMatchCommitTicks) {
        fprintf(stderr, "[net] the restart at race tick %d came too late (race tick %d): this machine desyncs\n",
                t + kPcMatchCommitTicks, PcRaceTick());
    }
    PcNetMatchRestartAt(t + kPcMatchCommitTicks, why);
}

/**
 * Round SR1: the vote's seam. Whether the humans' newest requests for @p stage carry a restart: today a solo event's
 * one request (PcNetMatchCanRestart refuses 2+ humans); a later vote counts its slots here (a majority, the time to
 * answer) and the grant below stays as it is.
 * @return the slot whose request is granted, -1 none
 */
int RestartVotes(const PcNetServer* srv, int stage)
{
    for (int i = 0; i < g.numSlots && i < kNetMaxSlots; i++) {
        if (srv->restartReq[i] == stage) {
            return i;
        }
    }
    return -1;
}

/**
 * Round COCHAL: a co-op career event's End Event and Restart Event requests (END, RESTART), before a frame closes: the
 * first that may be asked now flags the asker's slot in it (pc/ctm/eventvote.cpp: the partner's vote). Under g.mu.
 */
void ServerEventAsk(PcNetServer* srv)
{
    int slot = srv->endReqSlot, what = kPcCtmVoteEnd;
    for (int i = 0; i < g.numSlots && i < kNetMaxSlots && slot < 0; i++) {
        if (srv->restartReq[i]) {
            slot = i;
            what = kPcCtmVoteRestart;
        }
    }
    if (slot < 0) {
        return;
    }
    const char* why = "";
    const int stage = what == kPcCtmVoteRestart ? srv->restartReq[slot] : PcNetMatchStage();
    const int can = PcCtmEventVoteCan(slot, what, &why) && stage == PcNetMatchStage();
    if (can) {
        PcNetServerFlagMark(srv, slot, what == kPcCtmVoteEnd ? kNetSlotEndEvent : kNetSlotRestart);
    } else if (srv->eventAskLogged != g.lastClosed / 60) {
        srv->eventAskLogged = g.lastClosed / 60;        // (each request comes three times)
        fprintf(stderr, "[net] server: slot %d's %s is refused: %s\n", slot, what == kPcCtmVoteEnd ? "End Event"
                : "Restart Event", stage == PcNetMatchStage() ? why : "it was for another heat");
    }
    srv->endReqSlot = -1;
    memset(srv->restartReq, 0, sizeof srv->restartReq);
}

/**
 * Round SR1: the server's grant of a Restart (before closing a tick): a human slot asked for the stage under way, the
 * race may restart (PcNetMatchCanRestart: a solo event riding, no host's end), so the frame about to close carries
 * the slot's kNetSlotRestart and every machine restarts at its tick + kPcMatchCommitTicks. A request that cannot be
 * granted is logged and dropped. Under g.mu.
 */
void ServerRestart(void)
{
    PcNetServer* srv = g.srv;
    if (PcCtmEventOn() && PcCtmCoop()) {
        ServerEventAsk(srv);
        return;
    }
    const int stage = PcNetMatchStage();
    int any = 0;
    for (int i = 0; i < g.numSlots && i < kNetMaxSlots; i++) {
        any |= srv->restartReq[i] != 0;
    }
    if (!any) {
        return;
    }
    const int slot = RestartVotes(srv, stage);
    const char* why = "allowed";
    const int can = slot >= 0 && !g.endDone && srv->endTick < 0 && PcNetMatchCanRestart(&why);
    if (slot < 0) {
        why = "it was for another heat";
    }
    if (can) {
        PcNetServerRestartMark(srv, slot);
        fprintf(stderr, "[net] server: slot %d's Restart is granted: the event restarts at race tick %d\n", slot,
                g.lastClosed + 1 + kPcMatchCommitTicks);
    } else {
        for (int i = 0; i < g.numSlots && i < kNetMaxSlots; i++) {
            if (srv->restartReq[i]) {
                fprintf(stderr, "[net] server: slot %d's Restart (stage %d) is refused: %s\n", i, srv->restartReq[i],
                        g.endDone || srv->endTick >= 0 ? "the match is ending" : why);
            }
        }
    }
    memset(srv->restartReq, 0, sizeof srv->restartReq);
}

/**
 * Round SR1: a client's newly confirmed frames (up to @p t, the tick about to run), read for a granted restart before
 * the tick runs: it ends the attempt at the flagged tick + kPcMatchCommitTicks, past any tick a client predicts
 * (holdDepth < kPcMatchCommitTicks). Under g.mu.
 */
void RestartScan(PcNetClient* c, int t)
{
    const int upTo = PcNetClientConfirmed(c) < t ? PcNetClientConfirmed(c) : t;
    for (int u = g.restartScanned + 1; u <= upTo; u++) {
        const int flags = PcNetClientFrameFlags(c, u);
        if (flags < 0) {
            continue;               // (not held: a trimmed window's; a race's frames are all held)
        }
        const PcNetFrameRec* f = PcNetClientFrame(c, u);
        if (f && PcCtmEventVoteSeen(f->flags, u)) {
            continue;               // round COCHAL: a co-op career event's: its riders' vote
        }
        RestartSeen(flags, -1, u, "the server's frame");     // (the slots' flags together)
    }
    if (upTo > g.restartScanned) {
        g.restartScanned = upTo;
    }
}

/**
 * Round L4: a replay between heats (ServerHeat's part): the host's end where the log has it between heats; the next
 * heat starts once the race is at its barrier and the card's shortest showing is over.
 * @return 1 when the frame closes no tick
 */
int ReplayHeat(uint64_t now)
{
    const PcInputLog* L = &sLog.rp;
    const int next = PcNetMatchNextHeat();
    const int gap = PcNetMatchBetweenHeats() || next > g.heat;
    if (!gap) {
        return 0;
    }
    if (!g.endDone && L->endClosed >= 0 && L->endTick < 0 && g.lastClosed >= L->endClosed) {
        g.endDone = 1;
        fprintf(stderr, "[replay] the log's host's end between heats (after race tick %d)\n", L->endClosed);
        PcNetMatchEndAt(-1, "the log's host's end between heats");
        return 1;
    }
    if (next <= g.heat || g.endDone) {
        return 1;
    }
    if (PcRaceAtBarrier() && now >= PcNetMatchCardDueNs()) {
        const int mh = PcNetMatchHeat();    // round SR1: the match's heat (next is the stage: a restart's counts)
        fprintf(stderr, "[replay] heat %d starts at race tick %d (the log: %d)\n", mh, PcNetMatchHeatBase(),
                mh >= 1 && mh - 1 < L->heats ? L->heatFirst[mh - 1] : -1);
        PcRaceStart();
        g.heat = next;
        memset(g.finished, 0, sizeof g.finished);
    }
    return 1;
}

/** Round L4: a replay's frame entry (ServerFrame's): the start, the heats, then the coming tick's frame from the
 *  log. */
void ReplayFrame(struct cGame* game, uint64_t now)
{
    const PcInputLog* L = &sLog.rp;
    if (g.viewer && sView.load) {
        // round RP1: the viewer's race (again) from the front end, as a client's from its accept
        if (!game && PcRaceLoad(&sView.desc, sView.slot)) {
            sView.load = 0;
            g.loaded = 1;
            fprintf(stderr, "[replay] viewer: the race loads (local slot %d)\n", sView.slot);
        }
        return;
    }
    if (!g.started) {
        if (!game || !PcRaceAtBarrier()) {
            return;
        }
        fprintf(stderr, "[replay] the race starts: %d ticks to re-run\n", L->ticks);
        HostSetVblankRate(g.viewer ? PcReplayViewRate() : kReplayRate);
        PcRaceStart();              // this frame leaves the barrier: it simulates tick 0
        g.started = 1;
        g.heat = 1;
        sView.skipRestarts = 0;
        if (g.viewer && L->heats > 0 && L->heatFirst[0] > 0) {
            // round SR1: a restarted solo event: the abandoned attempts fast-forwarded (as the skip), to the run
            sView.skipRestarts = L->heatFirst[0];
            fprintf(stderr, "[replay] viewer: the run starts at race tick %d (a restart): the attempts before it "
                    "are skipped\n", sView.skipRestarts);
            ViewerFast(1);
        }
    }
    if (!game || ReplayHeat(now)) {
        return;
    }
    const int t = PcRaceTick() + 1;
    if (t <= g.lastClosed) {
        return;
    }
    if (g.viewer && sView.stopTick >= 0) {
        PcRaceSkipFrame();          // round RP1: the race changed: no tick after it
        return;
    }
    if (t >= L->ticks) {
        if (g.viewer) {             // round RP1: the viewer holds the last picture (the results card's)
            if (!sView.ended) {
                sView.ended = 1;
                fprintf(stderr, "[replay] the log ends at race tick %d: the replay is over (hashes compared %u)\n",
                        L->ticks - 1, sLog.compared);
            }
            PcRaceSkipFrame();
            return;
        }
        fprintf(stderr, "[replay] the log ends at race tick %d (the race server's last frame): the re-run stops\n",
                L->ticks - 1);
        fflush(stderr);
        exit(0);
    }
    if (!g.endDone && L->endClosed >= 0 && L->endTick >= 0 && g.lastClosed >= L->endClosed) {
        g.endDone = 1;              // the host's end in a heat, as ServerHostEnd took it before closing this tick
        fprintf(stderr, "[net] server: the log's host's end: the match ends at race tick %d\n", L->endTick);
        PcNetMatchEndAt(L->endTick, "the log's host's end");
    }
    if (sView.skipRestarts > 0 && t >= sView.skipRestarts) {
        sView.skipRestarts = 0;
        ViewerFast(0);              // round SR1: the run's own start
    }
    g.game = game;
    const int voted = PcCtmEventVoteSeen(L->frames[t].flags, t);     // round COCHAL: a co-op career event's
    for (int i = 0; i < g.numSlots; i++) {
        PcNetServerClient* c = &g.srv->cl[i];
        RestartSeen(voted ? 0 : L->frames[t].flags[i], i, t, "the log's");    // round SR1: a granted restart
        const int bot = (L->frames[t].flags[i] & kNetSlotAuto) != 0;
        c->autoMode = bot;
        c->botTicks += (unsigned)bot;
        Feed(i, t, &L->frames[t].pad[i]);
        FeedFlags(i, t, L->frames[t].flags[i]);
    }
    g.lastClosed = g.srv->lastClosed = t;
}

/**
 * Round RP1: the viewer's replay stops at race tick @p t: the race changed there (@p what differs from the log's). No
 * tick runs after it; pc/net/replayview.cpp says so and leaves.
 */
void ViewerStop(int t, const char* what)
{
    if (sView.stopTick >= 0) {
        return;
    }
    sView.stopTick = t;
    fprintf(stderr, "[replay] the race changed at race tick %d (%s): the replay stops (the log is from build %s)\n", t,
            what, sLog.rp.build);
}

/**
 * Round L4: a replay's state hash of race tick @p t (a multiple of kNetHashEvery) against the log's. Round RP1: and its
 * motion hash @p m against a version 2 log's; a viewer stops where the hash that decides differs (ViewState).
 */
void ReplayHash(int t, uint64_t h, uint64_t m)
{
    const PcInputLog* L = &sLog.rp;
    const int k = t / kNetHashEvery;
    if (k >= L->numHashes || !L->hashes[k]) {
        return;
    }
    sLog.compared++;
    const int stateBad = L->hashes[k] != h;
    const int motionHave = L->motion && L->motion[k] && L->motionVersion == kMotionHashVersion;
    const int motionBad = motionHave && L->motion[k] != m;
    // what decides: the state hash (the log's own build; a version 1 log of another), else the motion hash
    // (another build's version 2 log); a viewer of a version 1 log of another build: the crossings (ViewerCrossings)
    const int stateDecides = !sLog.byMotion && !(g.viewer && !sView.strict);
    if (motionHave) {
        sLog.motionCompared++;
        if (motionBad && !sLog.motionDiffer) {
            fprintf(stderr, "[replay] %s: the motion hash of race tick %d is %016llx, the log's %016llx\n",
                    sLog.byMotion ? "MISMATCH" : "the motion hash differs", t, (unsigned long long)m,
                    (unsigned long long)L->motion[k]);
        }
        sLog.motionDiffer += (unsigned)motionBad;
    }
    if (stateBad) {
        if (!sLog.differ) {
            sLog.firstBad = t;
            fprintf(stderr, "[replay] %s: the state hash of race tick %d is %016llx, the log's %016llx\n",
                    stateDecides ? "MISMATCH" : "the state hash differs", t, (unsigned long long)h,
                    (unsigned long long)L->hashes[k]);
        }
        sLog.differ++;
    }
    if (!g.viewer) {
        return;
    }
    if (sView.strict && stateBad) {
        ViewerStop(t, "the state hash");
    } else if (!sView.strict && sView.motion && motionBad) {
        ViewerStop(t, "the motion hash");
    } else if (!sView.strict && sView.motion && motionHave && stateBad) {
        if (!sView.hashChanged) {
            fprintf(stderr, "[replay] race tick %d: the state hash differs where the motion hash matches: the hash "
                    "changed since build %s, not the race; the replay plays on\n", t, L->build);
        }
        sView.hashChanged++;
    }
}

/**
 * Round RP1: a version 1 log on another build (no comparable hash): each crossing of the re-run against the log's, in
 * order, up to race tick @p t (the tick just simulated): another heat, slot or tick, or one of the log's past due, is
 * where the race changed.
 */
void ViewerCrossings(int t)
{
    const PcInputLog* L = &sLog.rp;
    if (!g.viewer || sView.strict || sView.motion || sView.stopTick >= 0) {
        return;
    }
    for (; sView.crossSeen < sLog.numFinish; sView.crossSeen++) {
        const PcInputLogFinish* a = &sLog.finish[sView.crossSeen];
        const PcInputLogFinish* b = sView.crossSeen < L->numFinish ? &L->finish[sView.crossSeen] : NULL;
        if (!b || a->heat != b->heat || a->slot != b->slot || a->tick != b->tick) {
            ViewerStop(t, "a finish crossing");
            return;
        }
    }
    if (sView.crossSeen < L->numFinish && L->finish[sView.crossSeen].tick < t) {
        ViewerStop(t, "a finish crossing that did not come");
    }
}

/** Opens the socket (the first frame hook). @return 1 when the session runs */
int Open()
{
    g.opened = 1;
    if (g.mode == kServer && g.viewer) {
        return ViewerOpen();        // round RP1: the race from the log (no socket, no SSX3_RACE)
    }
    if (g.mode == kServer) {
        PcNetServerCfg cfg;
        PcRaceDesc d;
        char err[160];
        int i;
        memset(&cfg, 0, sizeof cfg);
        if (!ReadDescriptor() || !PcRaceParse(g.desc, &d, err, sizeof err)) {
            fprintf(stderr, "[net] SSX3_SERVER needs SSX3_RACE=descriptor: off\n");
            return g.mode = kOff, 0;
        }
        char why[240], kept[300];
        if (!PcNetTrackReady(&d.track, why, sizeof why)) {
            // round TN: a server without the race's imported track (or with another hash) would race another
            // course than the one the hub offered: it stops before it listens (the hub reads the line). Round RH1: a
            // re-run of a kept log (SSX3_NET_REPLAY: inputlog_check, the replays' check at a release) takes a
            // conversion that re-runs the log's races identically (its manifest's "replays")
            if (!sLog.replay || !PcNetTrackReplayKept(&d.track, kept, (int)sizeof kept)) {
                HostFatal("net", "server: %s", why);
            }
            fprintf(stderr, "[replay] %s\n", kept);
        }
        if (PlatNetParse(g.addr, "127.0.0.1", &cfg.bind) < 0 || cfg.bind.port < 1024) {
            PlatNetParse("7777", "127.0.0.1", &cfg.bind);
        }
        g.numSlots = cfg.numSlots = d.humans;
        cfg.minHumans = d.minHumans;    // round R2: a ranked match's fewest players at the go (0: none)
        cfg.holdAbsent = PcCtmHoldsAbsent(&d);  // round K4: a solo career: no bot rides an absent player (pc/ctm)
        cfg.career = d.ctm.on != 0;             // round CTMDROP1
        for (i = 0; i < d.humans && i < kNetMaxSlots; i++) {
            cfg.slotRider[i] = (uint8_t)i;
        }
        const char* rid = getenv("SSX3_NET_RACE_ID");
        uint64_t raceId = rid && *rid ? strtoull(rid, NULL, 0) : d.seed;
        PcSecServer sc;
        int secure;
        cfg.buildId = BuildId();
        cfg.dataHash = g.dataHash;  // round N3A: the simulation's disc data (pc/net/datahash.cpp)
        cfg.tablesHash = PcRaceTablesHash("the server's open");    // round N6: the boot's profiles and rules
        cfg.raceId = (uint32_t)raceId;
        cfg.desc = g.desc;
        if (sLog.replay) {
            ReplayOpen(&cfg);       // round L4: no socket, no client (exits on a refused log)
            g.lastClosed = g.lastBegun = -1;
            return 1;
        }
        if ((secure = ServerKeys(&sc, &cfg, raceId)) < 0) {
            return g.mode = kOff, 0;
        }
        cfg.sec = secure ? &sc : NULL;
        {
            // round H3: SSX3_NET_LOAD_WAIT=ms: the load deadline (the service's races: 60000 since round OL4);
            // unset, the start waits for every slot (the .bat races and the tests)
            const char* w = getenv("SSX3_NET_LOAD_WAIT");
            cfg.loadWaitMs = w && atoi(w) > 0 ? atoi(w) : 0;
            // round OL4: SSX3_NET_LOAD_STALL=ms: a slot whose load has not moved this long stalls (the go need not
            // wait for it); unset: kNetLoadStallMs with a load deadline, none without
            w = getenv("SSX3_NET_LOAD_STALL");
            cfg.loadStallMs = w && *w ? (atoi(w) > 0 ? atoi(w) : 0) : cfg.loadWaitMs > 0 ? kNetLoadStallMs : 0;
            // round N5: SSX3_NET_LOAD_CAP=ms: no slot ready by then (from the open), the race starts on the bot, or
            // is called off when no client is in it; unset: 3 times the load deadline (none without one)
            w = getenv("SSX3_NET_LOAD_CAP");
            cfg.loadCapMs = w && *w ? (atoi(w) > 0 ? atoi(w) : 0) : 3 * cfg.loadWaitMs;
            // round LS: SSX3_NET_GO_SYNC=ms: the loading screens' SYNCING before the go (0: none); unset kNetGoSyncMs
            w = getenv("SSX3_NET_GO_SYNC");
            cfg.goSyncMs = w && *w ? (atoi(w) > 0 ? atoi(w) : 0) : kNetGoSyncMs;
        }
        g.srv = (PcNetServer*)calloc(1, sizeof(PcNetServer));
        if (!g.srv || PcNetServerOpen(g.srv, &cfg) < 0) {
            PcSecWipe(&sc, sizeof sc);
            return g.mode = kOff, 0;
        }
        PcSecWipe(&sc, sizeof sc);
        g.srv->bot = Bot;
        g.srv->joinIn = PcSnapJoinServerIn;     // round K12b: a co-op career's snapshot join
        g.srv->joinWanted = PcSnapJoinWanted;
        ReadPadScript("SSX3_NET_BOT_PAD");  // round SM: a scripted bot (tests)
        PcRollbackGateOnly();       // round N3C: the results at the clients' tick (finish + 32), without a ring
    } else {
        const char* cap = getenv("SSX3_NET_CAP");
        const char* tf = getenv("SSX3_NET_TOKEN");
        uint8_t tok[kSecTokenBytes];
        static char addr[32];       // (g.addr points here)
#if defined(SSX3_RELEASE_BUILD) && defined(_WIN32)
        // round AP1's open item: the players' release exe takes no scripted pad (a script could ride onto the
        // boards); the box's Linux release client keeps it for release_race.sh (tools/online/vps)
        ReadPadScript(NULL);
        if (getenv("SSX3_NET_PAD"))
            fprintf(stderr, "[net] SSX3_NET_PAD: ignored (the Windows release build; a test switch)\n");
#else
        ReadPadScript("SSX3_NET_PAD");  // here, not in the constructor: the host's memory is set up by now
#endif
        if (g.hubTokenSet) {        // round H2: the hub's race.ready token (in memory), in place of a file
            memcpy(tok, g.hubToken, sizeof tok);
            PcSecWipe(g.hubToken, sizeof g.hubToken);
            g.hubTokenSet = 0;
            tf = "(the hub's race.ready)";
        }
        if (tf && *tf) {
            PcSecToken t;
            if (!PcSecAvailable() || (!g.hub && PcSecTokenLoad(tf, tok) < 0) || PcSecTokenParse(tok, &t) < 0) {
                fprintf(stderr, "[net] client: SSX3_NET_TOKEN: %s\n", PcSecAvailable() ? "not a connect token"
                        : "this build has no crypto (tools/pc/fetch_deps.sh: Monocypher)");
                return g.mode = kOff, 0;
            }
            if (!g.addr || !*g.addr) {
                g.addr = PlatNetAddrStr(&t.addr[0], addr);  // the token's first server
            }
            if (t.expiry <= PcSecUnixNow()) {
                fprintf(stderr, "[net] client: the connect token expired %lld s ago: ask for a new one\n",
                        (long long)(PcSecUnixNow() - t.expiry));
            }
            PcSecWipe(&t, sizeof t);
        }
        g.cli = (PcNetClient*)calloc(1, sizeof(PcNetClient));
        if (!g.cli || PcNetClientOpen(g.cli, g.addr, BuildId(), g.dataHash, g.wantSlot, NULL) < 0
            || (tf && *tf && PcNetClientSecure(g.cli, tok) < 0)) {
            PcSecWipe(tok, sizeof tok);
            return g.mode = kOff, 0;
        }
        PcSecWipe(tok, sizeof tok);
        PcSnapJoinSessionNew();
        g.cli->joinIn = PcSnapJoinClientIn;     // round K12b: a co-op career's snapshot join (the joiner's, the
        g.cli->joinable = !g.started && !g.loaded;  // partner's); a fresh process may join by one
        g.cli->tablesHash = PcRaceTablesHash("the connect");    // round N6: the first CONNECT goes at the next poll
        const char* tt = getenv("SSX3_NET_TEST_TABLES");
        if (tt && *tt) {
            g.cli->tablesHash = (uint32_t)strtoul(tt, NULL, 16);    // the refusal's test
        }
        if (g.spectate) {
            PcNetClientSpectate(g.cli);
        } else {
            ReadResume(g.cli);
        }
        if (cap && *cap) {
            g.cli->capFixed = !strcmp(cap, "adaptive") ? kNetCapAdaptive : atoi(cap) > 0 ? atoi(cap) : kNetPredictCap;
        }
        g.cli->holdDepth = g.ring - 2;
        g.cli->spectLag = g.spectLag;       // round SV1: 0, near-live (a test's fixed lag otherwise)
    }
    g.lastClosed = g.lastBegun = -1;
    if (g.pump && pthread_create(&g.pumpThread, NULL, Pump, NULL) != 0) {
        g.pump = 0;
    }
    g.pumpStarted = g.pump;
    return 1;
}

/**
 * Round OL1a: the host's end on the server: SSX3_CTL's "end" (the hub's command) or the private lobby's host's END
 * request (its pause menu's End match; another slot's is refused). In a heat: the match ends at the newest closed
 * tick + kPcMatchCommitTicks on every machine (the frames carry the tick ahead of it); between heats or at a heat's
 * barrier: at once, every client told by a goodbye (kNetByeHostEnd), the results so far logged, the race left.
 * @param gap 1 between heats (no tick runs)
 */
void ServerHostEnd(int gap)
{
    PcNetServer* srv = g.srv;
    const int slot = srv->endReqSlot;
    if (g.endDone || (!gHostCtlEnd && slot < 0)) {
        return;
    }
    if (PcCtmOn()) {
        return;                     // round K4: a career segment ends by its own path (pc/ctm PcCtmDropHold)
    }
    if (!gHostCtlEnd && slot != PcNetMatchHostSlot()) {
        fprintf(stderr, "[net] server: slot %d asked to end the match, but the host is slot %d: refused\n", slot,
                PcNetMatchHostSlot());
        srv->endReqSlot = -1;
        return;
    }
    const char* who = gHostCtlEnd ? "the hub's command" : "the host's End match";
    g.endDone = 1;
    sLog.endClosed = g.lastClosed;  // round L4: the input log's "end"
    if (gap) {
        sLog.endTick = -1;
        fprintf(stderr, "[net] server: %s between heats: the match ends now\n", who);
        PcNetMatchEndAt(-1, who);   // (ServerHeat: the goodbye, the results so far, the race left)
        return;
    }
    const int end = g.lastClosed + kPcMatchCommitTicks;
    sLog.endTick = end;
    fprintf(stderr, "[net] server: %s: the match ends at race tick %d\n", who, end);
    PcNetServerEnd(srv, end);
    PcNetMatchEndAt(end, who);
}

/**
 * Round OL1a: the server between heats (the last heat's end to the next heat's start): nothing is closed; once its own
 * race is at the next heat's barrier and every present player is too (or kHeatWaitMs has passed), the heat's START
 * goes out for a server time kStartLeadMs ahead, its first tick the previous heat's end + 1.
 * @return 1 when the frame closes no tick
 */
int ServerHeat(struct cGame* game, uint64_t now)
{
    const int next = PcNetMatchNextHeat();
    const int gap = PcNetMatchBetweenHeats() || next > g.heat;
    ServerHostEnd(gap);
    if (!gap) {
        return 0;
    }
    if (g.endDone && !g.endBye) {
        g.endBye = 1;               // the host's end reached between heats: every client is told, the race is left
        PcNetServerBye(g.srv, kNetByeHostEnd);
        PcNetMatchEndAt(-1, "the host's end between heats");
        return 1;
    }
    if (next <= g.heat) {
        return 1;                   // the card: the heat is over, its restart not begun
    }
    if (sLog.gapWritten != g.heat) {
        sLog.gapWritten = g.heat;   // round L4: the input log so far, at each heat's end
        char when[32];
        snprintf(when, sizeof when, "heat %d's end", g.heat);
        WriteInputLog(when);
    }
    if (!g.heatAnnounced && PcRaceAtBarrier()) {
        if (!g.heatBarrierNs) {
            g.heatBarrierNs = now;
        }
        int all = PcNetServerHeatReady(g.srv, next);
        if (all || now - g.heatBarrierNs > (uint64_t)kHeatWaitMs * 1000000ull) {
            // round HT1: not before the between-heats card's shortest showing (every machine's card started at the
            // heat's confirmed end, within a round trip of the server's)
            const uint64_t due = PcNetMatchCardDueNs();
            uint64_t at = now + (uint64_t)kStartLeadMs * 1000000ull;
            at = due > at ? due : at;
            g.heatAnnounced = 1;
            g.heatStartNs = at;
            PcNetServerHeatStart(g.srv, next, PcNetMatchHeatBase(), g.heatStartNs);
            fprintf(stderr, "[net] server: heat %d: %s: it starts in %d ms at race tick %d%s\n", PcNetMatchHeat(),
                    all ? "every player is at its barrier" : "the wait is over (late players: the bot)",
                    (int)((at - now) / 1000000ull), PcNetMatchHeatBase(),
                    at > now + (uint64_t)kStartLeadMs * 1000000ull ? " (the card's shortest showing)" : "");
        }
    }
    (void)game;
    if (!g.heatAnnounced || now < g.heatStartNs) {
        return 1;
    }
    PcRaceStart();                  // this frame leaves the barrier; the heat's ticks close from the next
    g.heat = next;
    const int mh = PcNetMatchHeat();    // round SR1: the match's heat (next is the stage)
    if (mh == 1 && PcNetMatchRestarts() > 0) {
        // round SR1: a restart: the log's heats and crossings are the run's from here (its frames stay: a re-run and
        // the replay's viewer re-simulate the abandoned attempts; the viewer skips them)
        sLog.heats = 0;
        sLog.numFinish = 0;
        fprintf(stderr, "[net] server: restart %d: the run starts again at race tick %d (the input log's heats and "
                "crossings from here)\n", PcNetMatchRestarts(), PcNetMatchHeatBase());
    }
    if (mh >= 1 && mh - 1 < kPcInputLogHeats) {
        sLog.heatFirst[mh - 1] = PcNetMatchHeatBase();       // round L4: the input log's heats
        sLog.heats = mh;
    }
    g.heatAnnounced = 0;
    g.heatBarrierNs = 0;
    memset(g.finished, 0, sizeof g.finished);   // round HT1: each heat's finish crossings are logged
    return 1;
}

/**
 * Round SR1: SSX3_NET_RESTART_AT=[H:]T[,...] (a test): the pause menu's Restart (its Yes) T race ticks into heat H
 * (default 1) of the attempt under way (from that heat's first race tick: the first attempt's 0, a restart's R + 2),
 * each entry in turn after the restart before it.
 */
void RestartTest(PcNetClient* c, uint64_t now)
{
    static const char* const at = getenv("SSX3_NET_RESTART_AT");
    if (!at || !*at || !g.started || g.resyncing) {
        return;
    }
    const char* p = at;
    for (int k = 0; k < g.restartAsked && p; k++) {
        p = strchr(p, ',');
        p = p ? p + 1 : NULL;
    }
    if (!p || !*p) {
        return;
    }
    const char* colon = strchr(p, ':');
    const char* comma = strchr(p, ',');
    const int heat = colon && (!comma || colon < comma) ? atoi(p) : 1;
    const int ticks = atoi(colon && (!comma || colon < comma) ? colon + 1 : p);
    const int base = PcNetMatchHeat() == heat ? PcNetMatchHeatBase() : -1;
    if (base < 0 || PcRaceTick() < base + ticks || PcNetMatchRestartPending() >= 0
        || PcNetMatchRestarts() != g.restartAsked) {
        return;
    }
    g.restartAsked++;
    fprintf(stderr, "[net] client: SSX3_NET_RESTART_AT=%s: Restart (the request) at race tick %d (the run's %d)\n",
            at, PcRaceTick(), PcRaceTick() - base);
    PcNetClientRestartReq(c, PcNetMatchStage(), now);
}

/**
 * Round OL1a: a client between heats (the last heat's end to the next heat's start): it polls, keeps its slot present
 * (READY 0 while it loads, READY heat at the barrier) and leaves the barrier at the heat's START; the host's end (a
 * goodbye between heats, or the frames' end tick) ends the match here too. SSX3_NET_END_AT=T (a test) sends End
 * match's request (the host's pause menu's Yes) at race tick T.
 * Round HE (fork issue #22): so does any other goodbye between heats: the server has gone (its match over while this
 * client still caught up, or it was told to exit), so no next heat's START will come.
 * @return 1 when the frame begins no tick
 */
int ClientHeat(PcNetClient* c, struct cGame* game, uint64_t now)
{
    static const char* const endAt = getenv("SSX3_NET_END_AT");    // a test: End match's Yes at this race tick
    if (endAt && *endAt && !g.endAsked && PcRaceTick() >= atoi(endAt)) {
        g.endAsked = 1;
        fprintf(stderr, "[net] client: SSX3_NET_END_AT=%s: End match (the request) at race tick %d\n", endAt,
                PcRaceTick());
        PcNetClientEndReq(c, now);
    }
    RestartTest(c, now);            // round SR1: SSX3_NET_RESTART_AT (a test of Restart)
    if (!g.endDone && c->byeReason == kNetByeHostEnd) {
        g.endDone = 1;
        PcNetMatchEndAt(-1, "the host ended the match between heats");
        return 1;
    }
    if (!g.endDone && c->endTick >= 0 && PcNetMatchEndTick() < 0) {
        PcNetMatchEndAt(c->endTick, "the host's end (the server's)");
    }
    const int next = PcNetMatchNextHeat();
    if (!PcNetMatchBetweenHeats() && next <= g.heat) {
        return 0;
    }
    if (g.gapHeat != next) {
        // round HT1: no catch-up between heats: every picture drawn (the card), at the normal rate. A catch-up's
        // fast-forward could leave the pictures dropped for the whole gap (a frozen screen, no card)
        g.gapHeat = next;
        HostSetVblankRate(1.0);
        PcNetGlueDiscard(0);
    }
    if (!g.endDone && c->endTick >= 0) {
        g.endDone = 1;              // the host's end, due later: between heats it is now
        PcNetMatchEndAt(-1, "the host's end (between heats)");
        return 1;
    }
    PcNetClientPoll(c, now);
    if (!g.endDone && c->state == kNetEnded) {
        // round HE (fork issue #22): the server's goodbye between heats: the match ends here as at the host's end
        // (the results so far, the race left: the hub's lobby), not on the card waiting for a heat that never starts
        g.endDone = 1;
        PcNetMatchEndAt(-1, "the server's goodbye between heats");
        return 1;
    }
    PcNetClientHeatWait(c, next > g.heat && PcRaceAtBarrier() ? next : 0);
    const int first = PcNetClientHeatStartDue(c, now);
    if (first >= 0 && next > g.heat) {
        PcRaceStart();              // this frame leaves the barrier
        g.heat = next;
        c->pendingRollback = -1;    // (the previous heat's corrections: past its end, no state of this heat)
        // round HS2: the heat's ring fills anew, as the race's first did: the last heat's reach would have bound the
        // prediction to the few points of the new one (a round trip's hold at its 8th tick, then a catch-up)
        g.maxReach = 0;
        // round HT1: the previous heat's finish is not this one's: a desync recovers (a snapshot or a reload)
        // instead of watching on as past the line (PcNetClientLostSync, ClientFrame's resync)
        c->finished = 0;
        g.localFinish = -1;
        g.heatSnap = first;         // round HD: the heat's start, kept as a snapshot once its ring holds it
        g.heatSnapWait = 0;
        for (int k = 0; k < 4; k++) {
            if (g.desyncHeat[k] >= 0 && g.desync[k] < 0) {
                g.desync[k] = first + g.desyncHeat[k];      // round HD: SSX3_NET_DESYNC's "h+N" (a test)
                fprintf(stderr, "[net] client: SSX3_NET_DESYNC: heat %d starts at race tick %d: the desync h+%d is "
                        "race tick %d\n", next, first, g.desyncHeat[k], g.desync[k]);
            }
        }
        // (round SR1: the match's heat, not the session's stage)
        fprintf(stderr, "[net] client: heat %d starts at race tick %d\n", PcNetMatchHeat(), first);
    }
    (void)game;
    return 1;
}

/**
 * Round K12c (pc/net/snapjoin.cpp): the server's instant state hash (PcNetGlueHash of the state, not the checks'
 * chains, at the entry of the frame after the tick) of every hash check's tick, the last kInstRing of them (17
 * minutes): a snapshot join's joiner hashes the state it restored at such a tick, and the server takes the restore
 * only when the hashes are equal.
 */
struct InstHash {
    int tick;                       ///< the race tick (0: none)
    unsigned long long hash;
};
enum { kInstRing = 2048 };
InstHash sInst[kInstRing];

extern "C" int PcCtmServerFrame(void);  // pc/ctm/world.cpp (round K2)

/** The server's part of a frame's entry: the start, then the coming tick's frame. */
void ServerFrame(struct cGame* game, uint64_t now)
{
    PcNetPad pads[kNetMaxSlots];
    int t, i;
    if (sLog.replay) {
        ReplayFrame(game, now);     // round L4: the frames from the log
        return;
    }
    PcNetServerPoll(g.srv, now);
    PcSnapJoinServerFrame(g.srv, now);  // round K12b: a snapshot join's time-out and end
    if (g.instPend > 0) {
        // round K12c: the instant hash of the last check tick's state as a client's snapshot of it holds it (the ring's
        // point of the frame entered after the tick: rider 1's place differs at the tick itself, measured)
        InstHash* x = &sInst[(g.instPend / kNetHashEvery) % kInstRing];
        x->tick = g.instPend;
        x->hash = PcNetGlueHash(game, 0);
        g.instPend = 0;
    }
    // round K2: a world segment's window (the race's submit set it); round LODGE1: from a rider's lodge visit on (its
    // return catches up from its own snapshot, at most a window older than its park), at most the visit's longest
    int keep = g.logKeep;
    for (i = 0; i < 2 && keep > 0; i++) {
        const int away = PcCtmWorldRiderParked(i) == kPcCtmParkLodge ? PcRaceTick() - PcCtmWorldParkTick(i) : 0;
        if (away > 0 && away <= PcSnapJoinLodgeTicks()) {
            keep = g.logKeep + away;
        }
    }
    if (g.srv->logKeep != keep) {
        PcNetServerLogKeep(g.srv, keep);
    }
    if (g.srv->calledOff) {
        // round R2 (RANKED.md 3.6): a ranked match with fewer players at the go than its descriptor's min_humans (the
        // no-shows logged by the session): called off before tick 0, as the load cap's; the hub re-queues the others
        exit(kExitCalledOff);
    }
    if (!g.started && PcCtmOn()) {
        // round CTMPOL1 (CTM_PLAY2.md B3): everyone closed the game while the segment loaded: the session was held for
        // the load cap (180 s), with no way to go on from the career page meanwhile. Nothing was ridden: called off
        // after kEmptyLoadMs (a reconnecting client is back in a second or two); the hub parks the session.
        if (PcNetServerPresent(g.srv)) {
            g.anyone = 1;
            g.emptyNs = 0;
        } else if (g.anyone && !g.emptyNs) {
            g.emptyNs = now;
        } else if (g.anyone && now - g.emptyNs >= (uint64_t)kEmptyLoadMs * 1000000ull) {
            fprintf(stderr, "[net] server: every player left while the career segment loaded: it is called off\n");
            exit(kExitCalledOff);
        }
    }
    if (!g.started) {
        int all = PcNetServerAllReady(g.srv);
        int go = !all && PcNetServerGoReady(g.srv);    // round OL3: the go's riders are all at the start line
        if (game && !g.announced && PcRaceAtBarrier() && (all || go || PcNetServerLoadDue(g.srv, now))) {
            if (!all && !go && !g.srv->loadDeadlineNs && !PcNetServerPresent(g.srv)) {
                // round N5: the load cap, and no player in the race (none connected, or all gone): nothing to race
                // for. The service sees the exit without standings (SESSION.md section 20).
                fprintf(stderr, "[net] server: the load cap (%d ms): no player is in the race: it is called off\n",
                        g.srv->cfg.loadCapMs);
                exit(kExitCalledOff);
            }
            if (!all && !go && !g.srv->loadDeadlineNs) {
                fprintf(stderr, "[net] server: the load cap (%d ms): no player is ready (%d connected): the race "
                        "starts on the bot, each player joins when loaded\n", g.srv->cfg.loadCapMs,
                        PcNetServerPresent(g.srv));
            }
            g.announced = 1;
            g.startNs = now + (uint64_t)kStartLeadMs * 1000000ull;
            fprintf(stderr, "[net] server: %s: the race starts in %d ms\n", all ? "every player is ready"
                    : go ? "every player loaded at the go is ready (the late slots start on the bot)"
                    : g.srv->loadDeadlineNs ? "the load deadline (the late slots start on the bot)"
                    : "the load cap (every slot starts on the bot)", kStartLeadMs);
            PcNetServerStart(g.srv, g.startNs, kPeriodNs);
        }
        if (game && PcRaceAtBarrier() && PcNetServerPresent(g.srv) > 0) {
            PcRaceCrashTest("load", -1);    // round N10: a test fault (SSX3_NET_SERVER_CRASH=load)
        }
        if (!g.announced || now < g.startNs) {
            return;
        }
        PcRaceStart();              // this frame leaves the barrier: it simulates tick 0
        g.started = 1;
        g.heat = 1;                 // round OL1a: the first heat
        sLog.heats = 1;             // round L4: the input log's first heat starts at race tick 0
        sLog.heatFirst[0] = 0;
    }
    if (!game) {
        return;
    }
    if (ServerHeat(game, now)) {
        // round DC2: a heat's last frames again to a client that lost them (once a tick period at most): no tick
        // closes until the next heat's start, and a client short of the heat's end held under RECONNECTING to it
        PcNetServerResend(g.srv, now);
        return;                     // round OL1a: between heats, or at the next heat's barrier: no tick to close
    }
    if (PcCtmServerFrame()) {
        PcNetServerResend(g.srv, now);  // round K2: a career world segment held (a prompt, the solo pause): no tick
        return;                         // runs, so none closes (its frozen client sends no inputs for it)
    }
    t = PcRaceTick() + 1;
    if (t <= g.lastClosed) {
        return;                     // the last frame simulated no tick (a pause): its frame stands
    }
    PcRaceCrashTest("tick", t);     // round N10: a test fault (SSX3_NET_SERVER_CRASH=T)
    g.game = game;
    ServerRestart();                // round SR1: a slot's Restart, granted into this tick's frame
    PcNetServerClose(g.srv, t, now, pads, !PcNetGlueInputsLive(game));
    const PcNetFrameRec* closed = PcNetServerFrame(g.srv, t);
    const int voted = closed && PcCtmEventVoteSeen(closed->flags, t);   // round COCHAL: a co-op career event's
    for (i = 0; i < g.numSlots; i++) {
        const PcNetServerClient* c = &g.srv->cl[i];
        const PcNetFrameRec* fr = PcNetServerFrame(g.srv, t);
        RestartSeen(fr && !voted ? fr->flags[i] : 0, i, t, "the server's grant");
        Feed(i, t, &pads[i]);
        FeedFlags(i, t, fr ? fr->flags[i] : 0);
        if (c->desyncTick >= 0 && c->desyncTick != g.loggedDesync[i]) {
            char names[600];
            int b, n = 0;
            g.loggedDesync[i] = c->desyncTick;
            names[0] = 0;
            for (b = 0; b < kStateHashGroups && b < 64 && n < (int)sizeof names - 16; b++) {
                if (c->desyncMask & (1ull << b)) {
                    n += snprintf(names + n, sizeof names - (size_t)n, " %s", PcStateHashGroupName(b));
                }
            }
            fprintf(stderr, "[net] server: slot %d's desync at tick %d: the groups that differ:%s\n", i,
                    c->desyncTick, n ? names : " (none known)");
        }
    }
    g.lastClosed = t;
}

/**
 * Round N3E: the performance overlay's network row (plat/perf PlatPerfSetNet), every 0.5 s of an online race: the
 * round trip (the mean of the last 16 clock samples, the server's hold time taken out) and its jitter (their mean
 * change), the datagrams lost each way over the last 5 s (out: sent and never acknowledged; in: the server's sequence
 * numbers that never came), the inputs' mean earliness at the server (FRAME's report), the ticks re-simulated a
 * second and the deepest rollback, the server's tick as estimated now, and the control state.
 * @param c the client
 * @param now the clock
 */
void PublishNet(PcNetClient* c, uint64_t now)
{
    const PcNetPeer* p = c->peer >= 0 ? &c->tr.peer[c->peer] : NULL;
    sPlatPerfNet n;
    double dt = (double)(now - g.netNs) / 1e9, sum = 0.0, jit = 0.0;
    int i, k = c->clockN < 16 ? c->clockN : 16;
    if (g.netNs && now - g.netNs < 500000000ull) {
        return;
    }
    memset(&n, 0, sizeof n);
    n.on = 1;
    for (i = 0; i < k; i++) {
        int at = (c->clockN - k + i) % 16, prev = (c->clockN - k + i + 15) % 16;
        sum += c->rttUs[at];
        if (i) {
            jit += c->rttUs[at] > c->rttUs[prev] ? c->rttUs[at] - c->rttUs[prev] : c->rttUs[prev] - c->rttUs[at];
        }
    }
    n.pingMs = k ? (float)(sum / k / 1000.0) : -1.0f;
    n.jitterMs = k > 1 ? (float)(jit / (k - 1) / 1000.0) : -1.0f;
    n.lossInPct = n.lossOutPct = -1.0f;
    n.resimPerS = -1.0f;
    if (g.netNs && p && dt > 0.0) {
        uint32_t* w = g.netLoss[g.netLossAt++ % 10];
        uint32_t sum[4] = {0, 0, 0, 0};
        w[0] = p->sent - g.netSent;
        w[1] = p->lostOut - g.netLost;
        w[2] = p->received - g.netRecv;
        w[3] = (uint16_t)(p->ackIn - g.netAckIn);
        for (i = 0; i < 10; i++) {
            for (int f = 0; f < 4; f++) {
                sum[f] += g.netLoss[i][f];
            }
        }
        n.lossOutPct = sum[0] ? 100.0f * (float)sum[1] / (float)sum[0] : 0.0f;
        n.lossInPct = sum[3] && sum[2] < sum[3] ? 100.0f * (float)(sum[3] - sum[2]) / (float)sum[3] : 0.0f;
        n.resimPerS = (float)((c->st.rollbackTicks - g.netResim) / dt);
    }
    n.leadMs = c->earlySpread == 0x7FFF ? -1.0f : (float)(c->earlyMean / 256.0 * (kPeriodNs / 1e6));
    n.rollbackMax = g.netDepth;
    n.coalesce = sCo.opt != 0 ? sCo.level : 0;     // round NC: the coalescing level (0: off)
    n.serverTick = (int)PcNetClientServerTick(c, now);
    n.ahead = PcRaceTick() - n.serverTick;
    snprintf(n.state, sizeof n.state, "%s", g.holdNs ? "HOLD" : c->ctrl == kNetCtrlPlayer ? "PLAYER"
             : c->ctrl == kNetCtrlCatchUp ? "CATCH-UP" : "WATCH");
    PlatPerfSetNet(&n);
    g.netNs = now;
    if (p) {
        g.netSent = p->sent;
        g.netLost = p->lostOut;
        g.netRecv = p->received;
        g.netAckIn = p->ackIn;
    }
    g.netResim = c->st.rollbackTicks;
    g.netDepth = 0;
}

/**
 * Round N3E: the recovery's presentation, at each client frame's entry. While the session recovers (a catch-up after a
 * drop, a rejoin or a desync, the desync's reload and its loading, a watcher's catch-up, a hold with the link lost),
 * the notice is RECONNECTING... (drawn by
 * pc/net/notice.cpp over the dimmed picture); once kReconShowFrames pictures have shown it, the game's pictures are
 * dropped (cNullGraphicsMan's discard: the window keeps the last one), so no fast-forward is seen. When the player has
 * the rider again (the handover), or watches, the pictures come back and RECONNECTED pops out once.
 * Round N4B: a watcher's catch-up is the one to its lag (kNetSpectateLag) after it began watching or resynchronised
 * (until the session's caughtUp; a notice already up stays through it, as after a restore, before the first tick sets
 * the catch-up's rate); later fast stretches (a hitch, a machine slower than real time: more than 30 ticks behind)
 * are a hitch's catch-up as a player's are (no notice; PcNetTickEnd draws one picture in kFastDrawEvery).
 * Round VF: a hold with the link lost (a server's pause: the alpha VPS's hypervisor stopped it for 9 s) simulates
 * nothing, so nothing runs fast to hide: its pictures stay drawn throughout (the race as it stands under the notice),
 * and the window keeps presenting and pumping its events (before VF: a still picture, no window pump for 7 s).
 * @param c the client
 * @param now the clock
 */
/**
 * Round RJ: this client's race was under way when its load began or ended: a rejoin (ACCEPT's started), a start that
 * said late, or a load done after the go (a slow loader on AUTO). Its race then catches up to the server's present.
 */
bool LateJoin(const PcNetClient* c)
{
    return g.mode == kClient && c && !g.spectate && !g.resyncing && c->acc.slot < kNetMaxSlots
           && (c->acc.started || c->late || (c->haveGo && c->goLocalNs && g.loadDoneNs >= c->goLocalNs));
}

void Reconnect(PcNetClient* c, uint64_t now)
{
    static const char kLinkLost[] = "the link is lost";
    if (g.failNs) {
        // round N10: a failed session is not a recovery: the notice ends without RECONNECTED (the failure's line
        // and the overlay's notice say why), and the pictures come back
        if (g.frozen) {
            g.frozen = 0;
            PcNetGlueDiscard(0);
        }
        g.recon = 0;
        return;
    }
    const int fast = c->state == kNetStarted && c->rate > 1.5;
    const char* why = g.resyncing || PcNetClientResyncWanted(c) ? "a desync"
                      : !g.started ? NULL
                      : c->state == kNetStarted && c->ctrl == kNetCtrlCatchUp ? "the server's bot has our rider"
                      : c->state == kNetStarted && c->ctrl == kNetCtrlWatch && !c->caughtUp && (fast || g.recon == 1)
                      ? "catching up to watch"
                      : g.notice == 2 ? kLinkLost : NULL;
    // round RJ: a late join's catch-up has the loading screen's SYNCING instead (from its load to the handover); a
    // desync's or a lost link's notice is shown as ever
    const bool catchUp = why && why != kLinkLost && !g.resyncing && !PcNetClientResyncWanted(c);
    if (catchUp && (g.cover == 1 || g.coverQuiet || (g.cover == 0 && g.coverOpt && PcRaceTick() < 0 && LateJoin(c)))) {
        why = NULL;
    }
    if (why && g.recon != 1) {
        fprintf(stderr, "[net] client: RECONNECTING... (%s) at race tick %d\n", why, PcRaceTick());
        g.recon = 1;
        g.reconNs = now;
        g.reconShown = 0;
        g.frozenFrames = 0;
        g.reconWhy = why;
    } else if (!why && g.recon == 1 && g.started) {   // (a reload's loading keeps it)
        fprintf(stderr, "[net] client: RECONNECTED at race tick %d after %.0f ms (%s; %u frames not shown)\n",
                PcRaceTick(), (double)(now - g.reconNs) / 1e6, g.reconWhy, g.frozenFrames);
        g.recon = 2;
        g.reconNs = now;
        if (g.frozen) {
            g.frozen = 0;
            PcNetGlueDiscard(0);
        }
    } else if (g.recon == 2 && now - g.reconNs > 1500000000ull) {
        g.recon = 0;
    }
    if (g.recon == 1 && g.frozen) {
        g.frozenFrames++;
        PcNetGlueDiscard(1);
    } else if (g.recon == 1 && g.reconShown++ >= kReconShowFrames && why != kLinkLost) {
        g.frozen = 1;
        PcNetGlueDiscard(1);
    } else if (g.recon == 1) {
        PcNetGlueDiscard(0);
    }
}

/** Round N4: the snapshot fields belong to the race loaded now (a new race starts them afresh). */
void SnapRace()
{
    if (PcRaceNumber() != g.snapRace) {
        g.snapRace = PcRaceNumber();
        g.snapSeen = g.snapPend = -1;
        g.snapFrom = g.snapUntil = 0;
    }
}

/**
 * Round N4: after a tick's BeginTick, a new tick whose state hash matched the server's: the rollback keeps a snapshot
 * of the state after it when one is due (pc/net/rollback PcRollbackSnapKeep).
 */
void SnapKeep(PcNetClient* c)
{
    SnapRace();
    if (c->hashGood != g.snapSeen) {
        g.snapSeen = c->hashGood;
        g.snapPend = c->hashGood > 0 ? c->hashGood : -1;
    }
    if (g.snapPend > 0) {
        int ai = PcRaceAiTick(g.snapPend);
        if (ai >= 0 && PcRollbackSnapKeep(g.snapPend, ai) < 0) {
            return;                 // round N4B: the frame after that tick is not entered yet: at the next frame
        }
        g.snapPend = -1;
    }
}

/**
 * Round HD: a heat's start (2 and later) kept as a snapshot: the state after its first tick (AI tick 0, the
 * pre-race), the heat's ring's first point. Until the heat's first hash-confirmed snapshot (its first check, then one
 * every 5 s) it is the only state a desync can go back to: without it a desync in the heat's first seconds reloaded
 * the race, or, in a hub race, left it for the lobby (the user's 2026-12-08 heat 2). It is the restart's own state
 * (the event restarted from the descriptor's seed and the heat number, every machine's alike), so it stands in for
 * a hash-confirmed one as a reload's tick 0 does; the heat's first check vouches for it afterwards (a desync again
 * before that drops it: SnapResync).
 */
void HeatSnap()
{
    if (g.heatSnap <= 0) {
        return;
    }
    const int ai = PcRaceAiTick(g.heatSnap);
    if (ai < 0 || PcRollbackRingTicks() <= 0) {
        if (++g.heatSnapWait > 600) {   // (10 s: the heat's ring never started)
            fprintf(stderr, "[net] client: no snapshot of heat %d's start (race tick %d): its ring did not start\n",
                    g.heat, g.heatSnap);
            g.heatSnap = 0;
        }
        return;                     // the heat's first frames: its ring holds no frame after its first point yet
    }
    const int r = PcRollbackSnapKeepWhy(g.heatSnap, ai, "a heat's start: the restart's state");
    if (r < 0) {
        return;
    }
    fprintf(stderr, "[net] client: heat %d's start (race tick %d) %s\n", g.heat, g.heatSnap,
            r ? "kept as a snapshot: a desync before the heat's first check goes back to it" : "not kept as a "
            "snapshot (none in the ring)");
    g.heatSnap = 0;
}

/**
 * Round HD: a heat with a next one ends at the results gate's release (the finish tick + 32, pc/net/rollback
 * PcRollbackGateTick): that tick's frame is the ring's last in the race's flow (the next frame's entry ends the ring:
 * the finish line's replay). Its tick is in lockstep, so that frame takes every correction of the heat; before HD the
 * lockstep began a tick later (OL1a's E + 1), where a correction found no ring and outlived it into the next heat.
 * @param t the tick the frame begins
 * @return the release tick as a race tick, or -1 (not a heat with a next one, no finish asked yet)
 */
int HeatEndLock(int t)
{
    if (PcNetMatchHeats() < 2 || PcNetMatchHeat() >= PcNetMatchHeats() || PcNetMatchEnded() || t < 1) {
        return -1;
    }
    const int gate = PcRollbackGateTick(), ai = PcRaceAiTick(t - 1);
    return gate >= 0 && ai >= 0 ? t - 1 + (gate - ai) : -1;
}

/**
 * Round N4: a desync's resynchronisation from the newest hash-confirmed snapshot (pc/net/rollback
 * PcRollbackSnapRestore), not a reload: the state after its tick is put back, the session forgets the ticks since
 * (PcNetClientRestartAt) and the catch-up re-runs them from the confirmed frames, as after a reload but from there. A
 * desync again before the run passed the one it recovered from drops that snapshot (and newer): the next try takes an
 * older one, or the reload.
 * @return 1 when this frame is done with (skipped: restored, the next frame begins the tick after the snapshot's; or
 *         not yet), 0 to reload
 */
int SnapResync(PcNetClient* c, struct cGame* game)
{
    int from = -1, r;
    SnapRace();
    if (g.snapFrom > 0 && c->desync.tick <= g.snapUntil) {
        PcRollbackSnapDrop(g.snapFrom);
    }
    r = PcRollbackSnapRestore(game, &from);
    if (r == 0) {
        PcRaceSkipFrame();          // the sound thread is busy: at the next frame
        return 1;
    }
    if (r < 0) {
        fprintf(stderr, "[net] client: no snapshot to resynchronise from: the race is reloaded\n");
        g.snapFrom = g.snapUntil = 0;
        return 0;
    }
    fprintf(stderr, "[net] client: resynchronising from the snapshot of race tick %d (the desync at %d; %d ticks to "
            "the server's tick %d)\n", from, c->desync.tick, (int)PcNetClientServerTick(c, PlatNetNowNs()) - from,
            (int)PcNetClientServerTick(c, PlatNetNowNs()));
    g.snapFrom = from;
    g.snapUntil = c->desync.tick > g.snapUntil ? c->desync.tick : g.snapUntil;
    PcNetClientRestartAt(c, from + 1);
    g.lastBegun = from;             // the frames go on from the tick after it (PcRaceTick is it now)
    g.maxReach = 0;
    PcRaceSkipFrame();              // (this frame's inputs were fed for the old tick: the next one begins it)
    return 1;
}

/** The on-screen notice of a hold (the performance overlay's notice line): @p kind 0 none, 1 waiting, 2 lost. Round
 *  K16: a hub session draws it with the overlay only: RECONNECTING... tells a player. */
void Notice(int kind)
{
    static const char* const kText[] = {0, "WAITING FOR THE SERVER", "CONNECTION LOST - WAITING FOR THE SERVER"};
    if (kind == g.notice) {
        return;
    }
    g.notice = kind;
    PlatPerfSetNotice(!g.hub || PlatPerfOverlayOn() ? kText[kind] : NULL);
}

/** The hold under way ends at @p now (frames came, or it gave up): its time, the notice off. */
void EndHold(PcNetClient* c, uint64_t now, const char* why)
{
    uint32_t ms;
    if (!g.holdNs) {
        return;
    }
    ms = (uint32_t)((now - g.holdNs) / 1000000ull);
    c->st.holdMs += ms;
    if (ms >= kNoticeAfterMs) {
        fprintf(stderr, "[net] client: held %u ms (%u frames drawn, not simulated) at race tick %d: %s\n", ms,
                g.holdSkips, PcRaceTick() + 1, why);
    }
    g.holdNs = 0;
    g.holdSkips = 0;
    Notice(0);
}

/**
 * Round DC2: this client's race has a settled end: its game flow is at the finish line (pc/net/race
 * PcRaceAtFinishLine; in a Race every human has crossed and the results gate released a confirmed finish tick), in the
 * match's last heat (a heat with a next one ends in the lockstep and goes on: ClientHeat), and not a free ride (whose
 * finish zones bring the finish line on every lap). From there to the race's end the places stand and no rider's pad
 * reaches the simulation (pc/net/race PcRaceTickInput: a finished rider's pad is neutral), so the ticks left need no
 * frame from the server: the newest confirmed inputs predict them as they were. A server silent for kEndSilentMs here
 * has ended the race (its last frames and goodbyes lost: DC1's run5, the player's 0.8.1 race): Hold takes it as its
 * goodbye.
 */
bool EndSettled(const PcNetClient* c)
{
    return g.started && c->finished && !PcNetFreeRideOn()
           && (PcNetMatchHeats() < 2 || PcNetMatchHeat() >= PcNetMatchHeats() || PcNetMatchEnded());
}

/**
 * Round K15: a career's server holds the world for an absent rider, and this client stands a ring's reach ahead of the
 * last frame by then. When the world runs on, its frames come one a tick: a client that ran on with them stayed that
 * far ahead, and the first correction was past the ring (an event waited for the partner, then ended on the staying
 * player's "desync"). So after a hold of kHeldSettleMs the frame waits until the prediction is back at its cap.
 */
bool HeldDeep(const PcNetClient* c, int t, uint64_t now)
{
    return PcCtmOn() && g.holdNs && now - g.holdNs >= (uint64_t)kHeldSettleMs * 1000000ull && c->state == kNetStarted
           && c->ctrl == kNetCtrlPlayer && c->confirmed >= 0 && t - c->confirmed > (c->cap > 0 ? c->cap : 8);
}

/**
 * Holds the frame that would begin tick @p t while the session says so (the prediction at the ring's reach; catching
 * up or watching, the tick's frame not here yet). The frame waits here up to kHoldSliceUs, polling and acknowledging;
 * if the hold goes on, the frame is skipped (pc/net/race PcRaceSkipFrame: no tick, no ring point, its picture drawn
 * from the state as it is), and the next frame waits again. So the window stays live, and a hold past
 * kNoticeAfterMs shows a notice ("connection lost" when nothing has arrived for kSilentMs). After kHoldMaxMs it
 * gives up and the frame runs on.
 * @param c the client
 * @param t the tick the frame would begin
 * @param now the clock; the clock after the wait on return
 * @return 1 when the frame is skipped
 */
int Hold(PcNetClient* c, int t, uint64_t* now)
{
    uint64_t end = *now + kHoldSliceUs * 1000ull;
    if (!PcNetClientMustHold(c, t, *now) && !HeldDeep(c, t, *now)) {
        EndHold(c, *now, "frames came");
        return 0;
    }
    if (!g.holdNs) {
        g.holdNs = *now;
        c->st.holds++;
    }
    do {
        PlatNetSleepUs(500);
        *now = PlatNetNowNs();
        PcNetClientKeepAlive(c, *now);
    } while (c->state == kNetStarted && *now < end && (PcNetClientMustHold(c, t, *now) || HeldDeep(c, t, *now)));
    if (c->state != kNetStarted || (!PcNetClientMustHold(c, t, *now) && !HeldDeep(c, t, *now))) {
        EndHold(c, *now, "frames came");
        return 0;
    }
    const bool settled = EndSettled(c);
    if (settled && *now - c->lastRecvNs >= (uint64_t)kEndSilentMs * 1000000ull) {
        // round DC2: the race's end is settled and the server has gone quiet: its end, as a goodbye would say (the
        // ticks left run on the newest confirmed inputs, then the podium and the results), not a 10 s hold, then
        // "Lost the race server ... No result counts" for a run the server had counted
        fprintf(stderr, "[net] client: the server is silent %u ms past the race's settled end (confirmed to race tick "
                "%d, the race at %d): taken as its goodbye\n", (unsigned int)((*now - c->lastRecvNs) / 1000000ull),
                c->confirmed, t - 1);
        c->state = kNetEnded;
        EndHold(c, *now, "the server's end taken as its goodbye");
        return 0;
    }
    if (*now - g.holdNs >= (uint64_t)kHoldMaxMs * 1000000ull) {
        if (!(PcCtmOn() && PcCtmCoop())) {
            EndHold(c, *now, "gave up");
            return 0;
        }                       // (round CTMDROP1: a co-op career never runs on past its ring: that was a false desync)
    }
    const bool coop = PcCtmOn() && PcCtmCoop();         // (round K15: "Waiting for <partner>" says it: coophud.cpp)
    if ((*now - g.holdNs >= (uint64_t)kNoticeAfterMs * 1000000ull
         || (coop && *now - c->lastRecvNs >= (uint64_t)kSilentMs * 1000000ull)) && !settled) {
        // (round DC2: none at a settled end: its short wait ends in the podium, not in a lost connection)
        Notice(*now - c->lastRecvNs >= (uint64_t)kSilentMs * 1000000ull ? 2 : coop ? 0 : 1);
        if (g.notice == 2 && g.hub && *now - g.goneNs >= (uint64_t)kGoneAskMs * 1000000ull) {
            // round K16: the link is lost and the service says the event (the career's segment) is over: its server
            // is gone, so nothing will answer: out now, not RECONNECTING... until the session's 10 s of silence
            g.goneNs = *now;
            if (PcHubRaceGone()) {
                fprintf(stderr, "[net] client: the service says it is over (the server silent for %u ms): giving up\n",
                        (unsigned int)((*now - c->lastRecvNs) / 1000000ull));
                c->state = kNetFailed;
                EndHold(c, *now, "the server is gone");
                return 0;
            }
        }
    }
    g.holdSkips++;
    PcRaceSkipFrame();
    return 1;
}

/**
 * The rollback ring during a catch-up (pc/net/rollback PcRollbackCatchUp): frames far before the server's tick take
 * no point (they cannot be a rollback's target), so a fast-forward costs only the updates. The target is the server's
 * estimated tick less 30 (the client catches up at or after it, so every tick it can then roll back to has a point);
 * it is cancelled at the catch-up's end. Then the hold's depth follows the ring's reach (PcRollbackRingTicks).
 */
void CatchUpRing(PcNetClient* c, int t, uint64_t now)
{
    int on = !g.spectate && c->ctrl == kNetCtrlCatchUp && !c->caughtUp, ai = PcRaceAiTick(t - 1), reach, next;
    int est = (int)PcNetClientServerTick(c, now) - 30;
    if (on && t >= 2 && ai >= 0 && est > t) {
        PcRollbackCatchUp(ai + (est - (t - 1)));
        g.catchUpRing = 1;
    } else if (!on && g.catchUpRing) {
        PcRollbackCatchUp(0);
        g.catchUpRing = 0;
    }
    // a rollback reaches confirmed + 1, at most hold - 1 back. While the ring fills (the race's first live ticks)
    // nothing older is live, so the session's depth stands; a reach that shrank (paused frames) binds.
    reach = PcRollbackRingTicks();
    if (reach > g.maxReach) {
        g.maxReach = reach;
    }
    c->holdDepth = reach <= 4 ? g.ring - 2 : reach < g.maxReach || reach - 1 > g.ring - 2 ? reach - 1 : g.ring - 2;
    // And after tick t has run, the ring must still reach the first tick not confirmed: that tick's frame may push out
    // a point with a run of frames without one behind it. (Before this a client whose link had paused stood one tick
    // too far ahead now and then: its first correction was "past the ring", a desync that was none.)
    next = PcRollbackRingTicksNext();
    if (reach > 4 && next > 0 && next + 1 < c->holdDepth) {
        if (c->ctrl == kNetCtrlPlayer && c->confirmed >= 0 && t - c->confirmed == next + 2 && g.ringWait != t) {
            g.ringWait = t;
            fprintf(stderr, "[net] client: tick %d waits: after it the ring would reach %d ticks back (%d now), the "
                    "first tick not confirmed is %d\n", t, next, reach, c->confirmed + 1);
        }
        c->holdDepth = next + 1;
    }
}

void PauseFaults(uint64_t now);

/**
 * Round NC: the rollback work per tick the model expects at level @p k: a correction appears at a tick's top with
 * probability sCo.rate, @p d ticks deep; it is done k ticks after the last rollback or when it appears, whichever is
 * later, so a rollback re-simulates d plus its wait, every max(gap, k) ticks (gap geometric). In ns.
 * @param maxNs receives one rollback's expected work at that level (may be null)
 */
double CoCost(int k, double d, double* maxNs)
{
    const double p = sCo.rate > 0.02 ? (sCo.rate < 1.0 ? sCo.rate : 1.0) : 0.02;
    double interval = k, wait = 0.0, q = 1.0;
    int gap;
    for (gap = 1; gap < k; gap++) {
        wait += (k - gap) * p * q;      // a correction at gap waits k - gap more ticks
        q *= 1.0 - p;
    }
    interval += q / p;                  // E[max(gap, k)] = k + (1 - p)^k / p
    if (maxNs) {
        *maxNs = sCo.fixNs + (d + k - 1) * sCo.tickNs;
    }
    return (sCo.fixNs + (d + wait) * sCo.tickNs) / interval;
}

/**
 * Round NC: the coalescing level for the coming tick. Adaptive (the default): the lowest k whose expected rollback
 * work per tick (CoCost) is within the average budget (a lower level than the one in force only well within it:
 * 80%), at most kCoMaxLevel; 1 until a rollback's cost has been measured. SSX3_NET_COALESCE=1-4: that level; 0: 1.
 */
void CoLevel()
{
    int k;
    if (sCo.opt >= 0) {
        sCo.level = sCo.opt > 0 ? sCo.opt : 1;
        return;
    }
    if (sCo.tickNs <= 0.0 || sCo.depth <= 0.0) {
        sCo.level = 1;
        return;
    }
    for (k = 1; k < kCoMaxLevel; k++) {
        const double lim = (k < sCo.level ? 0.8 : 1.0) * sCo.avgUs * 1000.0;
        if (CoCost(k, sCo.depth, NULL) <= lim) {
            break;
        }
    }
    sCo.level = k;
}

/**
 * Round NC: tick @p t's top has a correction pending at tick @p m (PcNetClientPeekTick): 1 to put its rollback off,
 * 0 to do it now; @p why receives the reason (kCo*). Done now: with coalescing off or at level 1; when due (level ticks
 * since the last rollback); and always before anything needs the confirmed state: a lockstep's ticks (a heat's end, a
 * free ride's commit: lockFrom, and the tick before), the finish watch (watchFrom: confirmed ticks only from there),
 * a finish asked for (the results gate's release, which the next frame's entry may end the ring at), a session not
 * the player's (catching up, watching, a resynchronisation), the ring's reach (the tick would leave it, or the hold's
 * depth, at the next top), the prediction cap, and the frame budget (the rollback would cost more than kCoMaxUs one
 * tick later, while it does not now). Put off: a frame whose picture is dropped (a fast catch-up: at most one
 * rollback per drawn picture), or not yet due. The state hashes wait meanwhile (none at or after m is compared), the
 * results gate's confirmed tick stays before m (PcNetTickEnd) and the snapshots keep only hash-confirmed states.
 */
int CoDefer(PcNetClient* c, int t, int m, int* why)
{
    const int reach = PcRollbackRingTicks(), cap = c->cap > 0 ? c->cap : 15;
    double now, next;
    if (sCo.opt == 0) {
        return *why = kCoDue, 0;
    }
    if (c->lockFrom >= 0 && t >= c->lockFrom - 1) {
        return *why = kCoLock, 0;
    }
    if (c->watchFrom >= 0 && t >= c->watchFrom - 1) {
        return *why = kCoWatch, 0;
    }
    if (PcRollbackGateTick() >= 0) {
        return *why = kCoGate, 0;
    }
    if (c->ctrl != kNetCtrlPlayer || g.resyncing || g.recon || g.cover == 1 || c->resync) {
        return *why = kCoCtrl, 0;
    }
    if (reach <= 0 || t + 1 - m >= reach - 2 || t + 1 - m > c->holdDepth) {
        return *why = kCoReach, 0;
    }
    if (t + 1 - m > cap) {
        return *why = kCoCap, 0;
    }
    now = sCo.fixNs + (t - m) * sCo.tickNs;
    next = now + sCo.tickNs;
    if (sCo.tickNs > 0.0 && now <= sCo.maxUs * 1000.0 && next > sCo.maxUs * 1000.0 && sCo.opt < 0) {
        return *why = kCoCost, 0;
    }
    if (!sCo.drawn) {
        return *why = kCoDropped, 1;
    }
    if (sCo.lastDone > t) {
        sCo.lastDone = -1;          // (a resynchronisation went back)
    }
    if (sCo.level <= 1 || sCo.lastDone < 0 || t - sCo.lastDone >= sCo.level) {
        return *why = kCoDue, 0;
    }
    return *why = kCoPutOff, 1;
}

/** Round NC: one window's statistics line (@p what: "the last N ticks" or "the race"). */
void CoLog(PcNetClient* c, const CoStats* w, const char* what)
{
    const double period = kPeriodNs / 1e6;
    const double send = w->sendN ? w->sendNs / 1e6 / w->sendN : 0.0;
    const double age = w->ageN ? w->ageNs / 1e6 / w->ageN : 0.0;
    const double lead = w->leadN ? w->leadSum / w->leadN : 0.0, rtt = w->rttN ? w->rttSum / w->rttN : 0.0;
    if (!w->ticks) {
        return;
    }
    fprintf(stderr, "[net] client: rollbacks, %s (%u ticks): coalescing %s, level now %d (ticks at 1/2/3/4: %u/%u/%u/"
            "%u); done %u (%.1f/s, %u ticks re-simulated, %.1f/s), put off %u, in dropped pictures %u; done because "
            "due %u, lockstep %u, finish watch %u, results gate %u, not the player's %u, reach %u, cap %u, frame "
            "budget %u; work a frame that rolled back %.2f ms (max %.2f), a tick %.2f ms; the model: a tick %.3f ms, a "
            "rollback's fixed part %.3f ms, depth %.1f, corrections on %.0f%% of ticks; depth seen %.1f = rtt %.1f + "
            "send %.1f + lead %.1f + wait %.1f ms (%.1f ticks); past the line sent neutral %u; corrections %u, of "
            "finished riders %u\n", what, w->ticks,
            sCo.opt < 0 ? "adaptive" : sCo.opt == 0 ? "off" : "fixed", sCo.level, w->level[1], w->level[2],
            w->level[3], w->level[4], w->done, w->done * 60.0 / w->ticks, w->resim, w->resim * 60.0 / w->ticks,
            w->why[kCoPutOff], w->why[kCoDropped], w->why[kCoDue], w->why[kCoLock], w->why[kCoWatch],
            w->why[kCoGate], w->why[kCoCtrl], w->why[kCoReach], w->why[kCoCap], w->why[kCoCost],
            w->workN ? w->workNs / 1e6 / w->workN : 0.0, w->workMax / 1e6, w->workNs / 1e6 / w->ticks,
            sCo.tickNs / 1e6, sCo.fixNs / 1e6, sCo.depth, 100.0 * sCo.rate,
            w->depthN ? w->depthSum / w->depthN : 0.0, rtt, send, lead, age, (rtt + send + lead + age) / period,
            w->neutral, w->mis, w->misFinished);
}

/** Round NC: adds window @p w into the race's statistics. */
void CoAdd(CoStats* race, const CoStats* w)
{
    int i;
    race->ticks += w->ticks;
    for (i = 0; i <= kCoMaxLevel; i++) {
        race->level[i] += w->level[i];
    }
    race->done += w->done;
    race->resim += w->resim;
    for (i = 0; i < kCoOutcomes; i++) {
        race->why[i] += w->why[i];
    }
    race->workN += w->workN;
    race->workNs += w->workNs;
    race->workMax = w->workMax > race->workMax ? w->workMax : race->workMax;
    race->sendNs += w->sendNs;
    race->sendN += w->sendN;
    race->depthSum += w->depthSum;
    race->depthN += w->depthN;
    race->neutral += w->neutral;
    race->mis += w->mis;
    race->misFinished += w->misFinished;
    race->rttSum += w->rttSum;
    race->rttN += w->rttN;
    race->leadSum += w->leadSum;
    race->leadN += w->leadN;
    race->ageNs += w->ageNs;
    race->ageN += w->ageN;
}

/** Round NC: closes window statistics: the session's frame waits since the last close go into it. */
void CoClose(PcNetClient* c)
{
    sCo.win.ageNs = c->st.ageNs - sCo.ageNs0;
    sCo.win.ageN = c->st.ageN - sCo.ageN0;
    sCo.ageNs0 = c->st.ageNs;
    sCo.ageN0 = c->st.ageN;
}

/**
 * Round NC: a client session's coalescing starts afresh (@p stats 1: its statistics too; 0, a resynchronisation's
 * reload: they go on): the level 1, no cost measured.
 */
void CoReset(int stats)
{
    const int opt = sCo.opt, avg = sCo.avgUs, mx = sCo.maxUs;
    const CoStats win = sCo.win, race = sCo.race;
    const uint64_t ageNs0 = sCo.ageNs0;
    const uint32_t ageN0 = sCo.ageN0;
    memset(&sCo, 0, sizeof sCo);
    sCo.opt = opt;
    sCo.avgUs = avg;
    sCo.maxUs = mx;
    sCo.level = 1;
    sCo.lastDone = sCo.pend = -1;
    sCo.drawn = 1;
    if (!stats) {
        sCo.win = win;
        sCo.race = race;
        sCo.ageNs0 = ageNs0;
        sCo.ageN0 = ageN0;
    }
}

/**
 * Round NC: tick @p t's top in @p game, the pending correction @p m (PcNetClientPeekTick; -1: none). The level is set
 * for the tick (CoLevel) and CoDefer decides. Put off, the corrected inputs go into the race's timeline now, as when a
 * rollback is done (the newest predictions with them); the rollback comes at a later top, from the earliest pending
 * tick.
 * @return the rollback's tick, taken from the session (PcNetClientTakeRollback), or -1 (none now)
 */
int CoTop(PcNetClient* c, struct cGame* game, int t, int m)
{
    int why, u, s;
    PcNetPad p;
    const int fresh = c->st.mispredicted != sCo.seenMis;
    if (sCo.win.ticks >= kCoWindow) {
        char what[48];
        CoClose(c);
        snprintf(what, sizeof what, "the last %u ticks", sCo.win.ticks);
        CoLog(c, &sCo.win, what);
        CoAdd(&sCo.race, &sCo.win);
        memset(&sCo.win, 0, sizeof sCo.win);
    }
    sCo.seenMis = c->st.mispredicted;
    sCo.rate += ((fresh ? 1.0 : 0.0) - sCo.rate) / 64.0;
    for (s = 0; s < g.numSlots && s < kNetMaxSlots; s++) {
        const uint32_t d = c->st.misSlot[s] - sCo.seenSlot[s];
        sCo.seenSlot[s] = c->st.misSlot[s];
        sCo.win.mis += d;
        if (d && PcNetGlueRiderFinished(game, c->acc.slotRider[s])) {
            sCo.win.misFinished += d;   // a finished rider's input differed: nothing the simulation reads
        }
    }
    CoLevel();
    sCo.win.ticks++;
    sCo.win.level[sCo.level]++;
    if (c->watchFrom < 0 || t < c->watchFrom) {
        // the depth's parts while the local rider races (past its finish the watch runs behind on purpose)
        sCo.win.rttSum += c->rttMs;
        sCo.win.rttN++;
        if (c->earlySpread != 0x7FFF) {
            sCo.win.leadSum += c->earlyMean / 256.0 * (kPeriodNs / 1e6);
            sCo.win.leadN++;
        }
    }
    if (m < 0) {
        sCo.pend = -1;
        return -1;
    }
    if (sCo.pend < 0 && (c->watchFrom < 0 || t < c->watchFrom)) {
        const double d = t - m;
        sCo.depth = sCo.depth > 0.0 ? sCo.depth + (d - sCo.depth) / 32.0 : d;
        sCo.win.depthSum += d;
        sCo.win.depthN++;
    }
    if (CoDefer(c, t, m, &why)) {
        sCo.win.why[why]++;
        sCo.pend = m;
        for (u = m; u < t; u++) {
            for (s = 0; s < g.numSlots; s++) {
                PcNetClientInput(c, s, u, &p);
                Feed(s, u, &p);
                FeedFlags(s, u, PcNetClientUsedAway(c, s, u));
            }
        }
        return -1;
    }
    sCo.win.why[why]++;
    sCo.pend = -1;
    m = PcNetClientTakeRollback(c, t);
    if (m >= 0) {
        sCo.lastDone = t;
        sCo.win.done++;
        sCo.win.resim += (unsigned int)(t - m);
    }
    return m;
}

/** Round NC: 1 when the local rider was past the line at race tick @p k's end, in that tick's newest run. */
int FinishedAt(int k)
{
    const int r = k >= 0 ? k % kNetRing : 0;
    return k >= 0 && g.finTick[r] == k && g.finYes[r];
}

/**
 * Round NC (docs/online/SESSION.md 40): the local rider's input once it is past the line. The simulation never reads
 * a finished rider's pad: pc/net/race.cpp PcRaceTickInput gives every slot whose rider has finished
 * (cRider::mFinishTime >= 0, simulation state) a neutral pad at each tick, the only way a slot's samples reach its
 * cInputPad; the spectate controls, the pause menu and the results read this machine's device. A press sent after the
 * finish only made every other client roll back (a confirmed input that differed from their prediction) for nothing.
 * So tick @p t's input goes out neutral once the finish is final: the rider past the line at the end of the newest
 * tick whose state no correction can change (confirmed, before the rollback @p m done now and any put off), and at
 * the end of tick t - 1 (the state tick t reads its pad against) in this frame's run. A free ride's next lap starts at
 * a tick the final finish sets, a heat's restart in the lockstep: the rider races again on every machine at the same
 * tick, and its input is the pad again from there. SSX3_NET_FINISH_NEUTRAL=0: the pad as before.
 * @return 1 when the tick's input goes out neutral
 */
int FinishNeutral(PcNetClient* c, int t, int m, const float* v)
{
    int k, any = 0;
    if (!g.finishNeutral || c->acc.slot >= kNetMaxSlots) {
        return 0;
    }
    if (t != g.finishTickSeen) {
        g.finishTickSeen = t;
        k = c->confirmed < t - 1 ? c->confirmed : t - 1;
        k = m >= 0 && k >= m ? m - 1 : k;
        k = c->pendingRollback >= 0 && k >= c->pendingRollback ? c->pendingRollback - 1 : k;
        g.finishOn = FinishedAt(k) && FinishedAt(t - 1);
        if (!g.finishOn && !FinishedAt(t - 1)) {
            g.finishSaid = 0;
        }
        if (g.finishOn) {
            for (k = 0; k < kNetButtons; k++) {
                any |= v[k] != 0.0f;
            }
            sCo.win.neutral += any;
            g.neutralTicks += any;
        }
    }
    if (g.finishOn && !g.finishSaid) {
        g.finishSaid = 1;
        fprintf(stderr, "[net] client: our rider is past the line (final at race tick %d's end): the input sent is "
                "neutral from race tick %d (the simulation reads no finished rider's pad)\n", c->confirmed < t - 1
                ? c->confirmed : t - 1, t);
    }
    return g.finishOn;
}

/** Round NC, a test (SSX3_NET_SLOW): burns @p us of CPU time on the game's thread (a slower machine). */
void Burn(int us)
{
    const uint64_t end = PlatNetNowNs() + (uint64_t)us * 1000ull;
    while (us > 0 && PlatNetNowNs() < end) {
    }
}

/**
 * Round N5, a test: SSX3_NET_READY_HOLD=MS holds this client's READY until MS after its race's load began (a client
 * stuck in its load: the load cap's AUTO start, then its late join).
 * @param now the clock
 * @return 1 while held
 */
int ReadyHeld(uint64_t now)
{
    static int sHoldMs = -1;
    if (sHoldMs < 0) {
        const char* e = getenv("SSX3_NET_READY_HOLD");
        sHoldMs = e && atoi(e) > 0 ? atoi(e) : 0;
    }
    if (!sHoldMs || now - g.loadNs >= (uint64_t)sHoldMs * 1000000ull) {
        return 0;
    }
    if (!g.readyHeldSaid) {
        g.readyHeldSaid = 1;
        fprintf(stderr, "[net] client: SSX3_NET_READY_HOLD: READY held until %d ms after the load began\n", sHoldMs);
    }
    return 1;
}

/**
 * Round RJ (fork issue #17): the sound effects muted (@p on) or restored, at the host's audio (host/plat/audio.c
 * PlatAudioMuteEffects: the SPU2 and IOP-CPU voices and the EE mixer's but the music's; the voices run on). While on,
 * the music's channel is looked up again each frame (a new song keeps playing). Round AU (fork issue #41): the music
 * holds its phase meanwhile (PcNetGlueMusicHold), and takes the race's present state with the restore.
 * @param why for the log
 */
void SfxMute(int on, const char* why)
{
    PcNetGlueMusicHold(on, PcRaceTick());
    if (on) {
        int keep[3];
        PcNetGlueMusicChannels(keep);
        if (!g.sfxMuted || memcmp(keep, g.musicCh, sizeof keep)) {
            memcpy(g.musicCh, keep, sizeof keep);
            PlatAudioMuteEffects(1, keep);
        }
    } else if (g.sfxMuted) {
        PlatAudioMuteEffects(0, g.musicCh);
    }
    if (on != g.sfxMuted) {
        fprintf(stderr, "[net] client: the sound effects %s (%s) at race tick %d\n", on ? "muted" : "restored", why,
                PcRaceTick());
    }
    g.sfxMuted = on;
}

/**
 * Round RJ: the catch-up behind the loading screen is over (@p why): its pictures as before (the screen dissolves from
 * its next drawn one: pc/hub/hubload.cpp), the sound effects back (CoverFrame). Until the handover the catch-up it
 * covered raises no RECONNECTING... (coverQuiet).
 */
void CoverEnd(const char* why)
{
    if (g.cover != 1) {
        return;
    }
    g.cover = 2;
    g.coverEndNs = PlatNetNowNs();
    g.coverQuiet = g.cli && g.cli->ctrl == kNetCtrlCatchUp;
    PcNetGlueDiscard(0);
    fprintf(stderr, "[net] client: the catch-up behind the loading screen is over at race tick %d after %.0f ms "
            "(%s; %u of its %u frames drawn): the screen dissolves\n", PcRaceTick(),
            (double)(PlatNetNowNs() - g.coverNs) / 1e6, why, g.coverPics, g.coverFrames);
}

/**
 * Round RJ, each frame of a client (after ClientFrame and Reconnect): the cover's end once the race runs at the
 * server's present (caught up, or no catch-up at all: a load done after the go whose start was not late), its
 * pictures (one every coverPicMs, the loading screen whole over each; every other frame's dropped), and the sound
 * effects muted while it, or RECONNECTING..., is up.
 * @param c the client
 * @param now the clock
 */
void CoverFrame(PcNetClient* c, uint64_t now)
{
    if (g.cover == 1) {
        const char* end = c->state == kNetFailed || c->state == kNetEnded || g.failNs ? "the session ended"
                          : g.resyncing ? "a desync's reload"
                          : !g.started || c->state != kNetStarted || (c->ctrl == kNetCtrlCatchUp && !c->caughtUp)
                            || c->rate > 1.5 ? NULL
                          : c->ctrl == kNetCtrlCatchUp ? "caught up: the handover follows"
                          : c->ctrl == kNetCtrlWatch ? "caught up to watch" : "the race runs at the server's present";
        if (end) {
            CoverEnd(end);
        }
    }
    if (g.cover == 1) {
        g.coverFrames++;
        g.coverDraw = !g.coverPicNs || now - g.coverPicNs >= (uint64_t)g.coverPicMs * 1000000ull;
        if (g.coverDraw) {
            g.coverPicNs = now;
            g.coverPics++;
        }
        PcNetGlueDiscard(1 + g.coverDraw);  // (a picture: pc/ui's alone, the loading screen; the race's dropped)
    }
    if (g.coverQuiet && c->ctrl != kNetCtrlCatchUp) {
        g.coverQuiet = 0;           // the handover (or watching): a later loss shows RECONNECTING... as ever
    }
    // the sound effects come back as the screen starts to dissolve: after its hold over the first picture at the
    // present (pc/hub/hubload.cpp kCrossHoldMs, 250 ms)
    const bool held = g.cover == 2 && now < g.coverEndNs + kCoverHoldMs * 1000000ull;
    SfxMute(g.cover == 1 || held || g.recon == 1, g.cover == 1 ? "the catch-up behind the loading screen"
            : held ? "the loading screen's hold" : g.recon == 1 && g.reconWhy ? g.reconWhy
            : g.cover == 2 ? "the loading screen dissolves" : "the recovery is over");
}

/** The client's part of a frame's entry: connect, load, ready, start; then the frames, the rollback and the inputs. */
void Finish(const char* when);

void ClientFrame(struct cGame* game, uint64_t now)
{
    PcNetClient* c = g.cli;
    PcNetPad p;
    int t, s, u, m;
    // round N3C: the server ended the race (its goodbye) while this client was not racing: a desync's reload at the
    // race's end, a rejoin still loading. Nothing will start: it leaves, as a failed session does, but exits 0.
    // (Round HE: a goodbye between heats ends the match in ClientHeat.)
    int ended = c->state == kNetEnded && !g.started;
    if (c->logKeep != g.logKeep) {
        PcNetClientLogKeep(c, g.logKeep);       // round K2: a world segment's window (the race's submit set it)
    }
    if (c->state == kNetFailed || ended) {
        if (!g.failNs) {
            // round N3A: why, on the screen (the performance overlay's notice) and in the log, for a few seconds
            char why[sizeof g.failText];
            size_t i;
            g.failNs = now;
            if (ended) {
                snprintf(why, sizeof why, "the server has ended the event%s", g.resyncing ? " (we were resynchronising)"
                         : "");
            } else if (g.refusal[0]) {
                snprintf(why, sizeof why, "refused: %s", g.refusal);   // round TN: the race's imported track
            } else {
                PcNetClientFailText(c, why, sizeof why);
            }
            for (i = 0; why[i] && i < sizeof g.failText - 1; i++) {
                g.failText[i] = (char)(why[i] >= 'a' && why[i] <= 'z' ? why[i] - 32 : why[i]);
            }
            g.failText[i] = 0;
            g.notice = -1;
            PlatPerfSetNotice(g.failText);
            fprintf(stderr, ended ? "[net] client: %s: leaving\n" : "[net] client: the session failed: %s\n", why);
            if (g.hub && !g.loaded) {
                // round H2: a hub session before its race's load: the hub's front end is up, so the session ends
                // and the hub says why (no exit); the lines above stay for the log
                g.hubFailed = 1;
                PlatPerfSetNotice(NULL);
                Finish("the hub race's failure");
                g.mode = kOff;
                return;
            }
            if (g.hub) {
                // round N10 (SESSION.md 25): a hub race loading or under way whose server is gone (silent, crashed;
                // or it ended the race while we were not racing): no exit (the user's "it closed the game"). The
                // session ends, the race is left (at once; a load under way at its barrier) and the hub comes back
                // with the reason (PcHubRaceLost: its popup; the service's race.results may name a crash).
                fprintf(stderr, "[net] client: the hub race is left: back to the hub\n");
                PlatPerfSetNotice(NULL);
                PcHubRaceLost(why, ended);
                HostSetVblankRate(1.0);
                Finish("the hub race's lost server");
                g.mode = kOff;
                PcRollbackOff();
                PcRaceAbort();
                return;
            }
        }
        if (now - g.failNs < (uint64_t)kFailShowMs * 1000000ull && !getenv("SSX3_HIDDEN")) {
            return;
        }
        fprintf(stderr, "[net] client: exiting\n");
        exit(ended ? 0 : 3);        // nothing to race against (a later round: back to the front end)
    }
    if (g.started && game && PcNetClientResyncWanted(c) && !g.resyncing && !g.frozen) {
        PcRaceSkipFrame();          // round N3E: RECONNECTING... is shown before the reload (the picture stays on it)
        return;
    }
    if (g.started && game && PcNetClientResyncWanted(c) && !g.resyncing && SnapResync(c, game)) {
        return;                     // round N4: from a snapshot (the next frame goes on from its tick), or not yet
    }
    if (g.started && game && PcNetClientResyncWanted(c) && !g.resyncing && g.localFinish >= 0) {
        // round N5: our rider has finished and no snapshot can be put back: a reload would run past the race's end
        // (the server ends it meanwhile: SESSION.md 18.3, 20). The standings are the server's: we watch on.
        PcNetClientWatchOn(c, "our rider has finished, and no snapshot can be put back");
        return;
    }
    if (g.started && game && PcNetClientResyncWanted(c) && !g.resyncing && g.hub && g.spectate) {
        // round SV1: a hub race's spectator cannot reload in place either (below), and leaving would end its watch:
        // it reports nothing that counts (the server's simulation is the race), so it watches on unchecked
        PcNetClientWatchOn(c, "a hub race's spectator: no reload in place");
        return;
    }
    if (g.started && game && PcNetClientResyncWanted(c) && !g.resyncing && g.hub) {
        // round N5: a hub race cannot be reloaded in place: the real front end starts a race only through the hub's
        // hand-off, and its return takes the screen (the reload stalled there, and the race's end then closed the
        // game). The session ends as the pause menu's Quit does (the goodbye: the server's bot rides on) and the
        // race is left for the hub, whose Rejoin Race is the reload's way: the same slot, a catch-up from tick 0.
        fprintf(stderr, "[net] client: no snapshot to resynchronise from in a hub race: we leave it for the hub "
                "(Rejoin Race takes the slot back)\n");
        HostSetVblankRate(1.0);
        Finish("a desync in a hub race");
        g.mode = kOff;
        PcRollbackOff();
        PcRaceAbort();              // back to the front end at this frame: the hub (pc/hub hub_return)
        return;
    }
    if (g.started && game && PcNetClientResyncWanted(c) && !g.resyncing) {
        // a desync (DESIGN 4.6.3): the race again from its load, then the log fast-forwarded. A reload is a fresh
        // load (race.cpp's race_seed resets the scripts' play counts, RACE.md section 3): no scrub race since N1E.
        fprintf(stderr, "[net] client: resynchronising: the race is reloaded\n");
        g.resyncing = 1;
        g.started = 0;
        g.loaded = 0;
        g.lastBegun = -1;
        HostSetVblankRate(1.0);
        PcNetGlueDiscard(0);
        PcRaceAbort();
        return;
    }
    if (!g.started) {
        PcNetClientPoll(c, now);
        if ((c->state == kNetAccepted || g.resyncing) && !g.loaded && !(g.resyncing && game)) {
            PcRaceDesc d;
            char err[160];
            if (!PcRaceParse(c->acc.desc, &d, err, sizeof err)) {
                fprintf(stderr, "[net] client: the server's descriptor: %s\n", err);
                c->state = kNetFailed;
                return;
            }
            if (!PcNetTrackReady(&d.track, g.refusal, sizeof g.refusal)) {
                // round TN: the race's imported track is not this machine's (missing, or another hash): refused
                // before the load, with the reason (the hub's popup: PcNetHubFailText)
                fprintf(stderr, "[net] client: %s\n", g.refusal);
                c->state = kNetFailed;
                return;
            }
            g.numSlots = c->acc.numSlots;
            if (c->acc.slot == kNetSpectator && !g.spectate) {
                g.spectate = 1;     // round SV1: the accept decides (a hub token's slot 0xFF), not the environment
                fprintf(stderr, "[net] client: the accept says spectator: watching, no rider of our own\n");
            }
            if (!g.spectate) {
                PcRollbackOnline(g.ring);
                g.tooDeep = 0;      // round HD: the rollback's count of rollbacks past the ring is the race's now
            } else {
                PcRollbackGateOnly();   // round N3C: a spectator enters the results at the players' tick
            }
            if (!g.resyncing) {
                WriteResume(c);
            }
            if (c->acc.slot < kNetMaxSlots) {
                g.loaded = PcRaceLoad(&d, c->acc.slot);
            } else {
                // round SV1: a live spectator presents a human slot (the replay viewer's way: its camera, HUD and
                // sounds; its inputs from the server's frames, as every slot's); pc/net/spectate shows any rider
                const int shown = g.liveSlot >= 0 && g.liveSlot < d.humans ? g.liveSlot : 0;
                g.loaded = PcRaceLoad(&d, shown);
                if (g.loaded) {
                    PcRaceSetSpectator(1);
                    fprintf(stderr, "[net] client: a live spectator: slot %d presented (its inputs from the frames)\n",
                            shown);
                }
            }
            g.loadNs = now;
            g.cover = g.coverQuiet = 0;     // round RJ: per load (PcNetCoverCatchUp at its end)
            g.coverPics = g.coverFrames = 0;
            g.coverPicNs = 0;
        }
        if (g.loaded && game && PcRaceAtBarrier() && !ReadyHeld(now)) {
            PcNetClientReady(c);
        }
        if (!PcNetClientStartDue(c, now) || ((g.resyncing || c->late) && !(g.loaded && game && PcRaceAtBarrier()))) {
            return;                 // (round H3: a late start, the load deadline's, waits for our own barrier too)
        }
        PcRaceStart();
        g.started = 1;
        g.heat = 1;                 // round OL1a: the first heat
        g.restartScanned = -1;      // round SR1: (a reload's catch-up reads every frame's flags again)
        g.maxReach = 0;
        CoReset(!g.resyncing);      // round NC: (a resynchronisation's reload keeps the statistics)
        g.sampledTick = g.finishTickSeen = -1;
        g.finishOn = g.finishSaid = 0;
        for (u = 0; u < kNetRing; u++) {
            g.finTick[u] = -1;
        }
        g.neutralTicks = g.resyncing ? g.neutralTicks : 0;
        if (g.resyncing) {
            g.resyncing = 0;
            PcNetClientRestart(c);
        }
    }
    if (!game) {
        return;
    }
    switch (PcSnapJoinClientFrame(c, game, now)) {
    case 1:                         // round K12b: a snapshot join under way (its exchange: no tick)
        PcRaceSkipFrame();
        return;
    case 2:                         // its commit replay: the tick runs on neutral pads (nothing sent, no frame)
        memset(&p, 0, sizeof p);
        for (s = 0; s < g.numSlots; s++) {
            Feed(s, PcRaceTick() + 1, &p);
        }
        return;
    case 3:                         // restored: the frames go on from the snapshot's tick (SnapResync's way)
        g.lastBegun = PcRaceTick();
        g.maxReach = 0;
        PcRaceSkipFrame();
        return;
    default:
        break;
    }
    if (ClientHeat(c, game, now)) {
        return;                     // round OL1a: between heats, or at the next heat's barrier
    }
    if (g.nPause) {
        PauseFaults(now);
    }
    t = PcRaceTick() + 1;
    if (!c->finished && PcRaceAtFinishLine()) {
        PcNetClientFinished(c);     // round N5: a desync from here is not recovered (no ring, no snapshot)
        fprintf(stderr, "[net] client: the game flow is at the finish line at race tick %d: a desync from here is "
                "not recovered\n", t - 1);
    }
    if (t > g.lastBegun && c->state == kNetStarted) {
        CatchUpRing(c, t, now);
        RestartScan(c, t);                      // round SR1: a granted restart in the confirmed frames
        c->lockFrom = PcNetMatchLockFrom();     // round OL1a: a heat's last tick in lockstep
        c->tapAware = g.tapAware;               // round SR
        {
            const int fr = PcNetFreeRideLockFrom();     // round OF2: a free ride's commit tick, its settling
            const int he = HeatEndLock(t);              // round HD: from the results gate's release tick
            if (fr >= 0 && (c->lockFrom < 0 || fr < c->lockFrom)) {
                c->lockFrom = fr;
            }
            if (he >= 0 && (c->lockFrom < 0 || he < c->lockFrom)) {
                c->lockFrom = he;
            }
        }
        c->watchFrom = g.finishWatch ? PcNetSpectateFrom() : -1;  // round SR: past the finish, confirmed ticks only
        if (Hold(c, t, &now)) {
            return;                 // skipped: drawn, not simulated; the next frame tries again
        }
        // round OM1a: in a Showoff a differing AUTO flag re-simulates; round CTMDROP1: a co-op world: ABSENT too
        c->autoMatters = PcCtmWorldAwayMatters() ? 2 : PcNetFormatAutoMatters();
        c->silentMs = PcCtmOn() && PcCtmCoop() ? kNetCareerSilentMs : kNetSilentMs;
        m = CoTop(c, game, t, PcNetClientPeekTick(c, t, now));  // round NC: done now, or put off (coalesced)
        if (g.forceLock && m < 0 && c->lockFrom >= 0 && t >= c->lockFrom && t >= 1) {
            m = t - 1;              // round HD: SSX3_NET_FORCE_ROLLBACK=lock (ReadOptions)
            fprintf(stderr, "[net] client: SSX3_NET_FORCE_ROLLBACK: a rollback to race tick %d at the lockstep's "
                    "tick %d\n", m, t);
        }
        SnapKeep(c);                // round N4: a snapshot when a new hash matched
        HeatSnap();                 // round HD: a heat's start as a snapshot
        if (m >= 0 && t - m > g.netDepth) {
            g.netDepth = t - m;     // round N3E: the window's deepest rollback (the overlay's network row)
        }
        if (m >= 0) {
            // the corrected inputs into the race's timeline, then the rollback to m at this frame's update
            for (u = m; u < t; u++) {
                for (s = 0; s < g.numSlots; s++) {
                    PcNetClientInput(c, s, u, &p);
                    Feed(s, u, &p);
                    FeedFlags(s, u, PcNetClientUsedAway(c, s, u));
                }
            }
            if (PcRaceAiTick(m) >= 0) {
                if (PcRollbackRequest(PcRaceAiTick(m)) == kPcRollbackOutOfRing) {
                    PcNetClientLostSync(c, m, now, "a rollback past the ring");  // the ring has no point that old
                }
            } else {
                g.unrollable++;
            }
        }
        g.lastBegun = t;
    }
    if (c->state == kNetStarted || c->state == kNetEnded) {
        float v[kNetButtons];
        memset(&p, 0, sizeof p);
        if (c->acc.slot < kNetMaxSlots) {
            if (PcNetGlueInputsLive(game)) {
                float dev[kNetButtons];
                PcNetGlueDevicePad(dev);
                const int test = PcTestCtlPadHeld();        // round K15: a test's press, as the player's own pad
                if (sPadEv && !test) {
                    ScriptedPad(c->acc.slot, t, v);
                } else if (!test && PcTestCtlPad(v, kNetButtons)) {
                    // (round K15: a test's steady pad)
                } else if (test || !PcTestCtlAutopilot()
                           || !AutopilotPad(game, c->acc.slot, t, v)) {     // round AP1: the autopilot's, if it drives
                    memcpy(v, dev, sizeof v);
                }
                if (PcNetPauseNeutral(dev, kNetButtons)) {
                    memset(v, 0, sizeof v);     // round N3E: the pause menu has the pad; the rider rides on
                }
                if (FinishNeutral(c, t, m, v)) {
                    memset(v, 0, sizeof v);     // round NC: past the line no pad is read: nothing to correct
                }
                PcNetQuantise(v, &p);   // R4: the sample sent is the sample used
            }
            PcNetClientLocal(c, t, &p);
            if (t > g.sampledTick) {
                g.sampledTick = t;
                g.sampleNs = PlatNetNowNs();
                if (g.sendEarly) {
                    // round NC: the tick's input goes out now, at its top: its lead need not cover the frame's work
                    // (the rollback, the update), nor that work's variation (the lead's spread)
                    PcNetClientSendNow(c, t, g.sampleNs);
                    if (c->watchFrom < 0 || t < c->watchFrom) {
                        sCo.win.sendNs += PlatNetNowNs() - g.sampleNs;
                        sCo.win.sendN++;
                    }
                    g.sampleNs = 0;
                }
            }
        } else if (PcNetGlueInputsLive(game)) {
            float dev[kNetButtons];
            PcNetGlueDevicePad(dev);
            PcNetPauseNeutral(dev, kNetButtons);    // round SV1: a spectator's pause menu (its tests; nothing sent)
        }
        for (s = 0; s < g.numSlots; s++) {
            PcNetClientInput(c, s, t, &p);
            Feed(s, t, &p);
            FeedFlags(s, t, PcNetClientUsedAway(c, s, t));
            sAutoShown[s] = (unsigned char)(PcNetClientUsedAuto(c, s, t) != 0);  // round OL4: the name tags
        }
        sCo.hookNs = PlatNetNowNs();    // round NC: the frame's rollback, if any, runs from here (update_begin)
        sCo.resims = 0;
    }
}

void ClientDone();

/** Round PO: the session ended with a desync not recovered (watching on: this machine's standings may differ). */
int sEndUnchecked;

/**
 * Round K15: a career segment's goodbye comes with the server's last frames, and a rider past the finish line is drawn
 * some ticks behind them (round SR; a machine that hitched, more): the frames held are ridden first, fast, so an event
 * reaches its own end here too (its medals and results; it was "a quit" on every second client).
 * @return the frames held and not ridden yet (0: none, no career, or the session runs)
 */
int CareerByeBehind(const PcNetClient* c)
{
    enum { kCareerByeTicks = 1800 };    // (further behind, a rejoin's catch-up: the segment ends where it is)
    const int behind = c->confirmed - PcRaceTick();
    return c->state == kNetEnded && PcCtmOn() && !PcRaceFinished() && behind > 0 && behind <= kCareerByeTicks
           ? behind : 0;
}

/** @return the pace of those last frames: as a catch-up's (CliRate), 1 when there are none */
double CareerByeRate(const PcNetClient* c)
{
    const double r = 1.0 + CareerByeBehind(c) / 8.0;
    return r > 32.0 ? 32.0 : r;
}

/** @return 1 when nothing is left to ride before the segment ends here (kCareerByeMs at most) */
int CareerByeRidden(const PcNetClient* c)
{
    enum { kCareerByeMs = 3000 };
    static const PcNetClient* seen;
    static uint64_t seenNs;
    static int seenConfirmed;
    const int behind = CareerByeBehind(c);
    if (seen != c || seenConfirmed != c->confirmed) {
        seen = c;
        seenConfirmed = c->confirmed;
        seenNs = PlatNetNowNs();
        if (behind > 0)
            fprintf(stderr, "[net] client: the career segment's last %d ticks are here: ridden before its end\n",
                    behind);
    }
    return behind <= 0 || PlatNetNowNs() - seenNs > kCareerByeMs * 1000000ull;
}

/** The race's frame hook (pc/net/race PcRaceSetFrameHook): every frame's entry, held frames included. */
void Frame(struct cGame* game)
{
    if (g.mode == kOff || PcRollbackResimulating()) {
        return;
    }
    if (!g.opened && g.hashState != 2) {
        // round N3A: the data hash first (a thread of its own; the front end and the race's load go on meanwhile)
        if (g.hashState == 0) {
            g.hashState = 1;
            if (pthread_create(&g.hashThread, NULL, HashThread, NULL) != 0) {
                HashThread(NULL);
            }
        }
        if (g.hashState != 2) {
            return;
        }
    }
    pthread_mutex_lock(&g.mu);
    // round OL3b: the mode again, under the lock: an exit on another thread (AtExit) may have ended the session while
    // this frame waited for it
    if (g.mode != kOff && (g.opened || Open())) {
        if (g.mode == kServer) {
            ServerFrame(game, PlatNetNowNs());
        } else if (g.started && PcRaceFinished()) {
            CoverEnd("the race finished");  // round RJ: its results are seen
            SfxMute(0, "the race finished");
            ClientDone();           // round N3D (a race-exit client has exited at its race's end)
        } else {
            ClientFrame(game, PlatNetNowNs());
            if (g.mode == kClient && g.cli && g.started && g.cli->state == kNetEnded && PcCtmOn()
                && !PcRaceFinished() && CareerByeRidden(g.cli)) {
                PcRaceSessionOver("the server's goodbye: the career segment is over");   // round K4 (a Transport,
            }                                                                            // the hub's end, the drop)
            if (g.mode == kClient && g.cli) {
                Reconnect(g.cli, PlatNetNowNs());
                CoverFrame(g.cli, PlatNetNowNs());  // round RJ
            }
            if (g.mode == kClient && g.cli && g.started && game) {
                PublishNet(g.cli, PlatNetNowNs());
            }
        }
    }
    pthread_mutex_unlock(&g.mu);
}

/** Round N3D: the process's memory at @p when (the gates' peak working set per process; pc/net/procmem.c). */
void PrintMemory(const char* when)
{
    char line[256];
    PcProcMemLine(line, sizeof line);
    fprintf(stderr, "[net] memory at %s: %s\n", when, line);
}

/** The statistics and the goodbye (at exit, or a client's at its race's end), under g.mu. */
void Finish(const char* when)
{
    char line[3200];
    int k;
    g.quit = 1;
    for (k = 0; k < 2; k++) {
        if (g.chainN[k]) {
            fprintf(stderr, "[net] the checks' chains: %u %s ticks, %.2f us a tick (the state hash %.2f, the folds "
                    "%.2f), the slowest %.1f us\n", g.chainN[k], k ? "re-simulated" : "first-run",
                    (double)(g.chainNs[k][0] + g.chainNs[k][1]) / g.chainN[k] / 1e3,
                    (double)g.chainNs[k][0] / g.chainN[k] / 1e3, (double)g.chainNs[k][1] / g.chainN[k] / 1e3,
                    (double)g.chainMax[k] / 1e3);
        }
    }
    if (g.srv && sLog.replay) {
        // round L4: the replay's summary (no socket: nothing to report or close)
        const PcInputLog* L = &sLog.rp;
        FeatEnd();                  // round ACLOG: a re-run's counts, as its race's
        fprintf(stderr, "[replay] done (%s): race ticks 0 .. %d re-run of the log's %d; state hashes compared %u, "
                "differ %u%s\n", when, g.lastClosed, L->ticks, sLog.compared, sLog.differ,
                sLog.differ ? "" : sLog.compared ? ": MATCH" : " (none compared)");
        if (sLog.differ) {
            fprintf(stderr, "[replay] the first state hash that differs: race tick %d\n", sLog.firstBad);
        }
        if (L->motion) {            // round RP1: a version 2 log (inputlog_check.py reads this line)
            fprintf(stderr, "[replay] motion hashes compared %u, differ %u%s\n", sLog.motionCompared,
                    sLog.motionDiffer, sLog.byMotion ? " (they decide: another build's log)" : "");
        }
        if (g.viewer) {
            fprintf(stderr, "[replay] viewer: %s; the state hash changed (the motion hash matching) at %u check(s)\n",
                    sView.stopTick >= 0 ? "the race changed (stopped)" : "the race as the log has it",
                    sView.hashChanged);
        }
        free(g.srv);
        g.srv = NULL;
        PcInputLogFree(&sLog.rp);
    }
    if (g.srv) {
        RideLine("the session's end");  // round R1: unless the race's, a heat's or the host's end logged it
        FeatEnd();                  // round ACLOG
        PcNetServerEndRepeat(g.srv, g.endBye ? kNetByeHostEnd : 0);    // round DC2: the end said again (~0.45 s)
        WriteInputLog(when);        // round L4: the race's input log (SSX3_NET_INPUT_LOG)
        PcNetServerReport(g.srv, line, sizeof line);
        fprintf(stderr, "[net] server at tick %d: %s\n", g.lastClosed, line);
        PcNetServerShutdown(g.srv);
        g.srv = NULL;
    }
    if (g.cli) {
        unsigned int rb, fr, deep;
        if (g.started) {
            CoClose(g.cli);
            CoAdd(&sCo.race, &sCo.win);     // round NC: the coalesced rollbacks' race summary
            memset(&sCo.win, 0, sizeof sCo.win);
            CoLog(g.cli, &sCo.race, "the race");
            fprintf(stderr, "[net] client: slow machine (SSX3_NET_SLOW) %d us a tick, %d us a frame; input sent at "
                    "the tick's %s; past the line: %u ticks sent neutral that were not\n", g.slowUs, g.slowFrameUs,
                    g.sendEarly ? "top" : "end", g.neutralTicks);
        }
        PcNetClientReport(g.cli, line, sizeof line);
        PcRollbackOnlineStats(&rb, &fr, &deep);
        fprintf(stderr, "[net] client at tick %d (confirmed %d): %s; rollbacks done %u (%u frames), not in the ring "
                "%u, before the race %u, fast frames %u\n", g.lastBegun, g.cli->confirmed, line, rb, fr, deep,
                g.unrollable, g.fastFrames);
        PcNetClientShutdown(g.cli);
        g.cli = NULL;
    }
    memset(g.chainN, 0, sizeof g.chainN);
    PlatPerfSetNet(NULL);           // round N3E: the overlay's network row goes with the session
    g.netNs = 0;
    memset(g.netLoss, 0, sizeof g.netLoss);
    if (g.frozen) {
        PcNetGlueDiscard(0);        // and a recovery's freeze (the race ended, or the player left, meanwhile)
    }
    g.frozen = 0;
    g.recon = 0;
    CoverEnd(when);                 // round RJ: the loading screen dissolves, the sound effects come back
    SfxMute(0, when);
    g.coverQuiet = 0;
    PrintMemory(when);
}

/**
 * At exit: the statistics and goodbye; the session is off from here (as after every Finish). Round OL3b: exit() runs
 * on the thread that called it (SSX3_CTL's "exit", a hub stub's stop), so the game's thread can still run a frame or
 * more before the process ends: with the mode off, Frame (which looks again under the lock) leaves the torn-down
 * server or client alone. SSX3_NET_EXIT_HOLD=MS (a test) widens that window.
 */
void AtExit()
{
    const char* e = getenv("SSX3_NET_EXIT_HOLD");
    pthread_mutex_lock(&g.mu);
    Finish("exit");
    g.mode = kOff;
    pthread_mutex_unlock(&g.mu);
    if (e && atoi(e) > 0) {
        fprintf(stderr, "[net] SSX3_NET_EXIT_HOLD: the exit waits %d ms after the session's teardown\n", atoi(e));
        PlatNetSleepUs((unsigned)atoi(e) * 1000u);
    }
}

/**
 * Round N3D: a client's race is over (the flow has left the finish line for the results). Nothing is shared from here
 * on: the results are the game's presentation of the race's end, which every machine simulated alike (the checks'
 * chains cover every tick to there), over a replay of its own, with this machine's pad alone. So the session ends at
 * once, as at a race-exit client's exit: the statistics, the goodbye; rollback goes off (PcRollbackOff). The game
 * shows the results, then the menus (pc/net/race.cpp).
 */
void ClientDone()
{
    sEndUnchecked = g.cli && g.cli->unchecked;      // round PO: the podium's (pc/net/podium.cpp)
    fprintf(stderr, "[net] client: the race is over: the session ends (the results and the menus are this machine's)"
            "\n");
    Finish("the race's end");
    g.mode = kOff;
    PcRollbackOff();
}

/** Reads the fault and test options (constructor time). */
void ReadOptions()
{
    const char* e;
    int i;
    g.spectate = g.spectEnv = (e = getenv("SSX3_NET_SPECTATE")) && atoi(e) > 0;
    g.liveSlot = (e = getenv("SSX3_NET_SPECTATE_SLOT")) && *e ? atoi(e) : -1;     // round SV1 (tests)
    g.spectLag = (e = getenv("SSX3_NET_SPECTATE_LAG")) && atoi(e) > 0 ? atoi(e) : 0;
    g.ring = (e = getenv("SSX3_NET_RING")) && atoi(e) >= 8 ? atoi(e) : kRollbackDepth;
    g.pump = !((e = getenv("SSX3_NET_PUMP")) && !atoi(e));
    g.finishWatch = !((e = getenv("SSX3_NET_FINISH_WATCH")) && !atoi(e));     // round SR
    g.tapAware = !((e = getenv("SSX3_NET_TAP_PREDICT")) && !atoi(e));      // round SR
    g.exitAt = (e = getenv("SSX3_NET_EXIT_AT")) ? atoi(e) : -1;
    g.wantSlot = (e = getenv("SSX3_NET_SLOT")) && *e && atoi(e) >= 0 && atoi(e) < kNetMaxSlots ? atoi(e) : -1;
    g.resumePath = (e = getenv("SSX3_NET_RESUME")) && *e ? e : NULL;
    g.coverOpt = !((e = getenv("SSX3_NET_CATCHUP_COVER")) && !atoi(e));        // round RJ
    g.coverPicMs = (e = getenv("SSX3_NET_COVER_PIC_MS")) && atoi(e) > 0 ? atoi(e) : kCoverPicMs;
    g.desync[0] = g.desync[1] = g.desync[2] = g.desync[3] = -1;
    g.desyncRel[0] = g.desyncRel[1] = g.desyncRel[2] = g.desyncRel[3] = -1;
    g.desyncHeat[0] = g.desyncHeat[1] = g.desyncHeat[2] = g.desyncHeat[3] = -1;
    g.localFinish = -1;
    e = getenv("SSX3_NET_DESYNC");
    for (i = 0; e && *e && i < 4; i++, e = strchr(e, ',') ? strchr(e, ',') + 1 : NULL) {
        if (e[0] == 'f' && e[1] == '+') {
            g.desyncRel[i] = atoi(e + 2);   // round N4B: after the local rider's finish (PcNetTickEnd)
        } else if (e[0] == 'h' && e[1] == '+') {
            g.desyncHeat[i] = atoi(e + 2);  // round HD: after the next heat's start (ClientHeat)
        } else {
            g.desync[i] = atoi(e);
        }
    }
    // round HD, a test: SSX3_NET_FORCE_ROLLBACK=lock: each tick begun in a heat's lockstep (or a free ride's commit)
    // asks for a rollback of one tick with no correction due: a faithful re-simulation, the correction a slow client
    // has due there (its predicted ticks confirmed at once)
    g.forceLock = (e = getenv("SSX3_NET_FORCE_ROLLBACK")) && !strcmp(e, "lock");
    // round NC (docs/online/SESSION.md 40): SSX3_NET_COALESCE=0 (every correction's rollback at once, as before),
    // 1-4 (a fixed level), else adaptive; SSX3_NET_COALESCE_BUDGET=AVG_US,MAX_US; SSX3_NET_FINISH_NEUTRAL=0 (the pad
    // past the line sent as before); SSX3_NET_SEND_EARLY=0|1 (the tick's input sent at its end | top);
    // SSX3_NET_SLOW=US[,FRAME_US] (a test: US burned per simulated tick, FRAME_US more per first-run tick)
    e = getenv("SSX3_NET_COALESCE");
    sCo.opt = e && *e && atoi(e) >= 0 && atoi(e) <= kCoMaxLevel && strcmp(e, "adaptive") ? atoi(e) : -1;
    sCo.avgUs = kCoAvgUs;
    sCo.maxUs = kCoMaxUs;
    if ((e = getenv("SSX3_NET_COALESCE_BUDGET")) && *e) {
        int a = 0, b = 0;
        if (sscanf(e, "%d,%d", &a, &b) >= 1 && a > 0) {
            sCo.avgUs = a;
            sCo.maxUs = b > 0 ? b : sCo.maxUs;
        }
    }
    g.finishNeutral = !((e = getenv("SSX3_NET_FINISH_NEUTRAL")) && !atoi(e));
    g.sendEarly = (e = getenv("SSX3_NET_SEND_EARLY")) && *e ? atoi(e) != 0 : kSendEarlyDefault;
    g.slowUs = g.slowFrameUs = 0;
    if ((e = getenv("SSX3_NET_SLOW")) && *e) {
        sscanf(e, "%d,%d", &g.slowUs, &g.slowFrameUs);
        g.slowUs = g.slowUs > 0 && g.slowUs < 100000 ? g.slowUs : 0;
        g.slowFrameUs = g.slowFrameUs > 0 && g.slowFrameUs < 100000 ? g.slowFrameUs : 0;
    }
    CoReset(1);
    for (e = getenv("SSX3_NET_HITCH"); e && *e && g.nHitch < 4; e = strchr(e, ',') ? strchr(e, ',') + 1 : NULL) {
        if (sscanf(e, "%d:%d", &g.hitch[g.nHitch][0], &g.hitch[g.nHitch][1]) == 2) {
            g.nHitch++;
        }
    }
    for (e = getenv("SSX3_NET_PAUSE"); e && *e && g.nPause < 4; e = strchr(e, ',') ? strchr(e, ',') + 1 : NULL) {
        if (sscanf(e, "%d:%d", &g.pause[g.nPause][0], &g.pause[g.nPause][1]) == 2) {
            g.nPause++;
        }
    }
}

/**
 * Round N3E's test fault SSX3_NET_PAUSE=T:MS[,T:MS]: at the client's race tick T the player presses Start (the pause
 * menu), and MS ms later Cross (its first row, Return), each held 8 pad samples on player 1's device (host/plat/input
 * PlatInputTestPress): the user's pause, through the game's own input path. Wall-clock timed, so it works whether the
 * pause stops the race or not. First-run frames only (the frame hook).
 * @param now the clock
 */
void PauseFaults(uint64_t now)
{
    int i, t = PcRaceTick();
    for (i = 0; i < g.nPause; i++) {
        if (g.pauseStep[i] == 0 && t >= g.pause[i][0]) {
            g.pauseStep[i] = 1;
            g.pauseNs[i] = now;
            PlatInputTestPress(0, 0x0008, 8);
            fprintf(stderr, "[net] client: SSX3_NET_PAUSE: Start at race tick %d (the menu for %d ms)\n", t,
                    g.pause[i][1]);
        } else if (g.pauseStep[i] == 1 && now - g.pauseNs[i] >= (uint64_t)g.pause[i][1] * 1000000ull) {
            g.pauseStep[i] = 2;
            PlatInputTestPress(0, 0x4000, 8);
            fprintf(stderr, "[net] client: SSX3_NET_PAUSE: Cross (Return) at race tick %d\n", t);
        }
    }
}

/** SSX3_SERVER / SSX3_CONNECT, read before the game starts: the race waits at its barrier for the session. */
__attribute__((constructor)) void Boot()
{
    const char* sv = getenv("SSX3_SERVER");
    const char* cn = getenv("SSX3_CONNECT");
    const char* tk = getenv("SSX3_NET_TOKEN");
    const char* lg = getenv("SSX3_NET_LOG");
    const char* gk = getenv("SSX3_NET_GENKEY");
    const char* is = getenv("SSX3_NET_ISSUE");
    const char* rp = getenv("SSX3_NET_REPLAY");
    pthread_mutexattr_t a;
    if ((gk && *gk) || (is && *is)) {
        // round N3A's tools: a key, or a token (the backend's stand-in); the game does not start
        int rc = gk && *gk ? (PcSecKeyGenerate(gk) < 0 ? 1 : 0) : PcSecIssueMain(is);
        if (gk && *gk) {
            fprintf(stderr, "[net] %s a key in %s\n", rc ? "could not write" : "wrote", gk);
        }
        fflush(stderr);
        _exit(rc);
    }
    if (rp && *rp) {
        g.mode = kServer;           // round L4: a replay is the server's path, offline
        g.viewer = PcReplayViewOn();    // round RP1: in the game as a replay (pc/net/replayview.cpp)
        g.addr = g.viewer ? "viewer" : "replay";
        sLog.replay = rp;
        if (g.viewer) {
            PlatInputSetNeutral(1);     // the game gets no input: the viewer reads the presses (PlatInputNeutralPresses)
        }
    } else if (sv && *sv) {
        g.mode = kServer;
        g.addr = sv;
    } else if ((cn && *cn) || (tk && *tk)) {
        g.mode = kClient;
        g.addr = cn && *cn ? cn : NULL;
    } else if (PcNetHubWanted()) {
        g.armed = 1;                // round H2: armed for hub races; no session until race.ready (PcNetHubConnect)
    } else {
        return;
    }
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&g.mu, &a);
    g.logEvery = lg ? atoi(lg) : 0;
    ReadOptions();
    sLog.endClosed = sLog.endTick = -1;     // round L4
    sLog.path = g.mode == kServer && !sLog.replay && getenv("SSX3_NET_INPUT_LOG") && *getenv("SSX3_NET_INPUT_LOG")
                ? getenv("SSX3_NET_INPUT_LOG") : NULL;
    if ((g.mode == kClient || g.armed) && !getenv("SSX3_PRES_POOL")) {
        // a client rolls back: the presentation pool (host/plat/rollset.c) must be on from the arena's set-up
#ifdef _WIN32
        _putenv("SSX3_PRES_POOL=1");
#else
        setenv("SSX3_PRES_POOL", "1", 0);
#endif
    }
    PcRaceManualStart();
    PcRaceSetFrameHook(Frame);
    atexit(AtExit);
}

/** The test faults at the end of a client's first-run tick @p t: the crash, the freeze. */
void Faults(int t)
{
    int i;
    if (g.exitAt >= 0 && t >= g.exitAt) {
        fprintf(stderr, "[net] client: SSX3_NET_EXIT_AT: exiting at race tick %d without a goodbye\n", t);
        fflush(stderr);
        _exit(9);
    }
    for (i = 0; i < g.nHitch; i++) {
        if (g.hitch[i][0] == t) {
            fprintf(stderr, "[net] client: SSX3_NET_HITCH: frozen for %d ms at race tick %d\n", g.hitch[i][1], t);
            PlatNetSleepUs((unsigned int)g.hitch[i][1] * 1000u);
        }
    }
}

/**
 * The checks' chains (round N3C): every simulated tick's groups, each folded into the chain of its group since the
 * last check (tick % kNetHashEvery == 1 starts one), kept by tick in a ring larger than any rollback (a re-simulated
 * tick folds into the chain of the tick before it, re-simulated or not). The session compares the chains at the check
 * ticks, so a check covers every tick since the one before: a difference of a few ticks between two checks (round
 * N3B's S-c2, 6 ticks at the results' first frames) is seen at the next check, by group.
 */
struct ChainTick {
    int tick;                       ///< the race tick of the entry (-1: none)
    int whole;                      ///< 1 when the chain holds every tick since the last check
    unsigned int g[kStateHashGroups];
};
enum { kChainRing = 128 };          // > the deepest rollback (rollback.cpp kMaxDepth, 60) + a check's 30
ChainTick sChain[kChainRing];

/** Group hash @p v folded into chain @p c (32-bit FNV-1a; 0 stays 0 while the group is 0: an empty rider slot). */
unsigned int Fold(unsigned int c, unsigned int v)
{
    int b;
    if (c == 0 && v == 0) {
        return 0;
    }
    c = c ? c : 2166136261u;
    for (b = 0; b < 4; b++, v >>= 8) {
        c = (c ^ (v & 0xFF)) * 16777619u;
    }
    return c ? c : 1;
}

/**
 * Tick @p t's state into the checks' chains (every simulated tick from 1 on, re-simulated ones included); at a check
 * tick the chains and their 64-bit hash (pc/net/statehash.cpp's fold over the groups) go to the session. A client
 * whose chain misses a tick (none should: a race is simulated from its start, a reload too) sends nothing for that
 * check, and the session counts it missing.
 */
void TickHash(struct cGame* game, int t)
{
    unsigned int groups[kStateHashGroups];
    ChainTick* e = &sChain[t % kChainRing];
    const ChainTick* prev = &sChain[(t - 1) % kChainRing];
    int fresh = t % kNetHashEvery == 1, i, b, k = PcRollbackResimulating() ? 1 : 0;
    unsigned long long h = 14695981039346656037ull;
    uint64_t t0 = PlatNetNowNs(), t1, t2;
    PcNetGlueHash(game, groups);
    t1 = PlatNetNowNs();
    if (g.srv && !sLog.replay && t % kNetHashEvery == 0) {
        g.instPend = t;             // round K12c: its instant hash at the next frame's entry (ServerFrame)
    }
    e->whole = fresh || (prev->tick == t - 1 && prev->whole);
    for (i = 0; i < kStateHashGroups; i++) {
        e->g[i] = Fold(fresh || !e->whole ? 0 : prev->g[i], groups[i]);
    }
    e->tick = t;
    t2 = PlatNetNowNs();
    g.chainNs[k][0] += t1 - t0;
    g.chainNs[k][1] += t2 - t1;
    g.chainN[k]++;
    g.chainMax[k] = t2 - t0 > g.chainMax[k] ? t2 - t0 : g.chainMax[k];
    if (t % kNetHashEvery != 0 || !e->whole) {
        return;
    }
    unsigned long long m = 14695981039346656037ull;     // round RP1: the motion hash (every rider's pos, vel)
    for (i = 0; i < kStateHashGroups; i++) {
        unsigned int v = e->g[i];
        const int motion = PcStateHashMotionGroup(i);
        for (b = 0; b < 4; b++, v >>= 8) {
            h = (h ^ (v & 0xFF)) * 1099511628211ull;
            if (motion) {
                m = (m ^ (v & 0xFF)) * 1099511628211ull;
            }
        }
    }
    if (sLog.replay) {
        ReplayHash(t, h, m);        // round L4: against the log's (round RP1: the motion hash too)
    } else if (g.srv) {
        PcNetServerHash(g.srv, t, h, e->g, kStateHashGroups);
        MotionKeep(t, m);           // round RP1: the input log's version 2
    } else {
        PcNetClientTickHash(g.cli, t, h, e->g, kStateHashGroups);
    }
}

} // namespace

/**
 * Round N3E (pc/net/pause.cpp): 1 while this machine is an online client in a running race (the pause menu then runs
 * over the race). Constant through a race's frames, re-simulated ones included.
 */
/**
 * Round N3E (pc/net/notice.cpp): the recovery's notice: 0 none, 1 RECONNECTING..., 2 RECONNECTED; @p age its seconds.
 */
extern "C" int PcNetReconnectNotice(float* age)
{
    if (g.mode != kClient || !g.recon) {
        return 0;
    }
    if (age) {
        *age = (float)((double)(PlatNetNowNs() - g.reconNs) / 1e9);
    }
    return g.recon;
}

/**
 * Round CTMDROP1 (pc/ctm/world.cpp's card): 1 while the server's newest frame has the partner in human slot @p slot
 * absent and this client's own link is alive; a lost link of its own is "Your connection" (pc/net/notice.cpp).
 */
extern "C" int PcNetWaitsForPartner(int slot)
{
    if (g.mode != kClient || !g.cli || !g.started || slot < 0 || slot >= kNetMaxSlots
        || PlatNetNowNs() - g.cli->lastRecvNs >= (uint64_t)kSilentMs * 1000000ull)
        return 0;
    return g.cli->confirmed >= 0 && PcNetSlotAway(slot, g.cli->confirmed) == 1;
}

/** Round CTMDROP1 (pc/net/notice.cpp): 1 while RECONNECTING... stands for a co-op career's own lost link. */
extern "C" int PcNetOwnLinkLost(void)
{
    return g.recon == 1 && g.notice == 2 && PcCtmOn() && PcCtmCoop();
}

/** Round OL1a (pc/net/match.cpp): an online client's confirmed tick (every input up to it final); else INT_MAX. */
extern "C" int PcNetConfirmedTick(void)
{
    return g.mode == kClient && g.cli && g.started ? PcNetClientConfirmed(g.cli) : 0x7FFFFFFF;
}

/**
 * Round PO (pc/net/podium.cpp): 1 when this client's last session ended with a desync it did not recover (round N5's
 * watching on: its state, its standings included, may differ from the server's); 0 otherwise (and offline).
 */
extern "C" int PcNetEndUnchecked(void)
{
    return sEndUnchecked;
}

/**
 * Round SV1 (pc/net/spectate.cpp): the live spectator shows rider @p rider (cAI::Riders index, -1 none): WATCH tells
 * the server (presentation only: the riders' eye counts). No-op without a spectator session.
 */
extern "C" void PcNetWatchReport(int rider)
{
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli && g.cli->acc.slot == kNetSpectator && g.cli->watching != rider) {
        PcNetClientSetWatching(g.cli, rider);
        fprintf(stderr, "[net] client: the spectator shows rider %d\n", rider);
    }
    pthread_mutex_unlock(&g.mu);
}

/**
 * Round SV1: the spectators watching this machine's own rider, as the race server last said (WATCHERS); 0 for a
 * spectator, the server, a replay or offline.
 */
extern "C" int PcNetWatchers(void)
{
    const PcNetClient* c = g.cli;
    if (g.mode != kClient || !c || c->acc.slot >= kNetMaxSlots || c->acc.slot >= c->acc.numSlots) {
        return 0;
    }
    return PcNetClientWatchers(c, c->acc.slotRider[c->acc.slot]);
}

extern "C" int PcNetIsServer(void)
{
    return g.mode == kServer && !g.viewer;      // round RP1: a viewer presents as a client does
}

/** Round FCAM (pc/freecam.cpp: offline only): 1 while a session runs (a client's race, the server), else 0. */
extern "C" int PcNetSessionOn(void)
{
    return g.mode != kOff;
}

/**
 * Round K2 (pc/ctm, docs/online/CTM3_TECH.md 4.3): this session's frame logs keep the last @p ticks only (a world
 * segment: no replay, no rejoin from tick 0); 0 keeps all. Called at the race's submit on every machine.
 */
extern "C" void PcNetLogKeep(int ticks)
{
    pthread_mutex_lock(&g.mu);
    g.logKeep = ticks > 0 ? ticks : 0;      // (applied at the session's next frame: it may not be open yet)
    pthread_mutex_unlock(&g.mu);
    if (ticks > 0 && g.mode != kOff) {
        fprintf(stderr, "[net] %s: the frame log keeps the last %d ticks (a world segment; no input log)\n",
                g.mode == kServer ? "server" : "client", ticks);
    }
}

/**
 * Round K2 (pc/ctm/world.cpp): an online career's CAREER message: a client's command to the server (@p slot
 * ignored), or the server's echo to slot @p slot's client. @return 1 when sent (a session of that kind runs)
 */
extern "C" int PcNetCareerSend(int slot, int kind, int arg, int seq, int tick)
{
    PcNetCareerMsg m;
    int sent = 0;
    m.kind = (uint8_t)kind;
    m.arg = (uint16_t)arg;
    m.seq = (uint16_t)seq;
    m.tick = tick;
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli && g.started) {
        PcNetClientCareer(g.cli, &m, PlatNetNowNs());
        sent = 1;
    } else if (g.mode == kServer && g.srv) {
        PcNetServerCareer(g.srv, slot, &m, PlatNetNowNs());
        sent = 1;
    }
    pthread_mutex_unlock(&g.mu);
    return sent;
}

/** Round K2: the next CAREER message received (the server: a command and its slot; a client: an echo). @return 1 */
extern "C" int PcNetCareerTake(int* slot, int* kind, int* arg, int* seq, int* tick)
{
    PcNetCareerMsg m;
    int got = 0;
    *slot = -1;
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli) {
        got = PcNetClientCareerTake(g.cli, &m);
    } else if (g.mode == kServer && g.srv) {
        got = PcNetServerCareerTake(g.srv, slot, &m);
    }
    pthread_mutex_unlock(&g.mu);
    if (got) {
        *kind = m.kind;
        *arg = m.arg;
        *seq = m.seq;
        *tick = m.tick;
    }
    return got;
}

/**
 * Round OL1a (pc/net/pause.cpp): the private lobby's host chose End match (and Yes): the request goes to the server,
 * which ends the match for everyone at a shared tick (or at once between heats).
 * @return 1 when sent (an online client), 0 otherwise
 */
extern "C" int PcNetRequestEnd(void)
{
    int sent = 0;
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli && g.started) {
        PcNetClientEndReq(g.cli, PlatNetNowNs());
        fprintf(stderr, "[net] client: End match: the request is sent to the server\n");
        sent = 1;
    }
    pthread_mutex_unlock(&g.mu);
    return sent;
}

/**
 * Round SR1 (pc/net/pause.cpp; docs/online/MODES_ONLINE.md section 28): a solo event's pause menu chose Restart (and
 * Yes): the request goes to the server, which grants it into its next frame (netgame ServerRestart); every machine
 * restarts the event at that tick + kPcMatchCommitTicks.
 * @return 1 when sent (an online client whose race may restart), 0 otherwise
 */
extern "C" int PcNetRequestRestart(void)
{
    int sent = 0;
    const char* why = "not an online race";
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli && g.started && !g.spectate && PcNetMatchCanRestart(&why)) {
        PcNetClientRestartReq(g.cli, PcNetMatchStage(), PlatNetNowNs());
        sent = 1;
    }
    fprintf(stderr, "[net] client: Restart: %s\n", sent ? "the request is sent to the server" : why);
    pthread_mutex_unlock(&g.mu);
    return sent;
}

/**
 * Round COCHAL (pc/net/pause.cpp): a co-op career event's End Event or Restart Event (@p what, pc/ctm/eventvote.h)
 * chosen, and Yes: the request goes to the server, whose next frame asks the partner. @return 1 when sent
 */
extern "C" int PcNetRequestEventVote(int what)
{
    int sent = 0;
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli && g.started && !g.spectate) {
        if (what == kPcCtmVoteEnd) {
            PcNetClientEndReq(g.cli, PlatNetNowNs());
        } else {
            PcNetClientRestartReq(g.cli, PcNetMatchStage(), PlatNetNowNs());
        }
        sent = 1;
    }
    pthread_mutex_unlock(&g.mu);
    fprintf(stderr, "[net] client: %s: %s\n", what == kPcCtmVoteEnd ? "End Event" : "Restart Event",
            sent ? "the request is sent to the server" : "not an online race");
    return sent;
}

/**
 * Round K4 (pc/ctm PcCtmDropHold): the dedicated server's human slot @p slot: 1 absent (silent past kNetAbsentMs, its
 * goodbye, or no client), | 2 the bot drives it; 0 present, or not a server.
 */
extern "C" int PcNetServerSlotState(int slot)
{
    if (g.mode != kServer || !g.srv || slot < 0 || slot >= g.numSlots || slot >= kNetMaxSlots) {
        return 0;
    }
    pthread_mutex_lock(&g.mu);
    const PcNetServerClient* c = &g.srv->cl[slot];
    const int st = (c->absent || !c->used || c->joining == 1 ? 1 : 0) | (c->autoMode ? 2 : 0);   // (K12b: joining)
    pthread_mutex_unlock(&g.mu);
    return st;
}

/**
 * Round K4 (pc/ctm PcCtmDropHold): 1 when the dedicated server holds slot @p slot's own input for race tick @p tick
 * (sent before its goodbye or its silence: the world runs those ticks before it holds); 0 otherwise.
 */
extern "C" int PcNetServerSlotHasInput(int slot, int tick)
{
    if (g.mode != kServer || !g.srv || slot < 0 || slot >= g.numSlots || slot >= kNetMaxSlots || tick < 0) {
        return 0;
    }
    pthread_mutex_lock(&g.mu);
    const int has = g.srv->cl[slot].inTick[tick & (kNetRing - 1)] == tick;
    pthread_mutex_unlock(&g.mu);
    return has;
}

/**
 * Round K12c: the server's instant state hash of race tick @p tick (a hash check's: a multiple of kNetHashEvery, among
 * the last 2,048 checks) into @p hash (pc/net/snapjoin.cpp: a snapshot join's verdict; the server's frame thread).
 * @return 1 known, 0 not (another tick, too old, not a server)
 */
extern "C" int PcNetServerInstantHash(int tick, unsigned long long* hash)
{
    const InstHash* x = &sInst[(tick > 0 ? tick / kNetHashEvery : 0) % kInstRing];
    if (g.mode != kServer || !g.srv || tick <= 0 || tick % kNetHashEvery != 0 || x->tick != tick) {
        return 0;
    }
    *hash = x->hash;
    return 1;
}

/**
 * Round CTMDROP1 (pc/ctm/ctm.cpp): 1 when a new process holds the dedicated server's slot @p slot again: a career world
 * older than its frame window cannot be caught up from its start (the regroup).
 */
extern "C" int PcNetServerSlotFresh(int slot)
{
    if (g.mode != kServer || !g.srv || slot < 0 || slot >= g.numSlots || slot >= kNetMaxSlots) {
        return 0;
    }
    pthread_mutex_lock(&g.mu);
    const int fresh = g.srv->cl[slot].fresh && !g.srv->cl[slot].absent;
    pthread_mutex_unlock(&g.mu);
    return fresh;
}

/**
 * Round OL4: 1 while the server's bot rides human slot @p slot (AUTO: late at the go, a drop, a reconnect), as the
 * newest tick's inputs say; presentation only (the riders' name tags, pc/net/spectate.cpp), never simulation.
 */
extern "C" int PcNetSlotOnAuto(int slot)
{
    if (g.viewer) {                 // round RP1: the log's AUTO flag of the tick (ReplayFrame)
        return g.srv && slot >= 0 && slot < g.numSlots && slot < kNetMaxSlots && g.srv->cl[slot].autoMode;
    }
    return g.mode == kClient && g.cli && slot >= 0 && slot < kNetMaxSlots && sAutoShown[slot];
}

/**
 * Round R1 (pc/net/format.h): the server's riding line for the heat under way, once (race.cpp at the race's end,
 * match.cpp at a heat's end and the host's end, freeride.cpp at a session's end; Finish as the last resort).
 */
extern "C" void PcNetRideLog(const char* why)
{
    if (g.mode != kServer) {
        return;
    }
    pthread_mutex_lock(&g.mu);
    RideLine(why);
    FeatEnd();                      // round ACLOG
    pthread_mutex_unlock(&g.mu);
}

extern "C" int PcNetClientRacing(void)
{
    return g.mode == kClient && g.cli && g.started && !g.resyncing;
}

/**
 * Round N3E: the player quits the race (the pause menu's Quit): the statistics and the goodbye now, so the server's
 * bot takes the slot at once (a drop), and the session is over for this process; pc/net/race.cpp then leaves for the
 * menus.
 * @param why for the log
 */
/** Round LODGE1: this client leaves its rider for the lodge (PcNetClientQuit follows): its snapshot kept (snapjoin). */
extern "C" void PcNetClientLodge(struct cGame* game)
{
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli && g.started) {
        PcSnapOwnKeep(g.cli, game);
    }
    pthread_mutex_unlock(&g.mu);
}

extern "C" void PcNetClientQuit(const char* why)
{
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli) {
        fprintf(stderr, "[net] client: %s: the session ends; %s\n", why,
                g.spectate ? "the goodbye frees our spectator place" : "the server's bot takes our slot");
        HostSetVblankRate(1.0);
        PcNetGlueDiscard(0);
        Finish("the player's quit");
        g.mode = kOff;
        PcRollbackOff();
    }
    pthread_mutex_unlock(&g.mu);
}

/**
 * pc/hooks.cpp's tick_end, first: the state hash every kNetHashEvery ticks (the server sends it, a client keeps it for
 * the comparison, re-simulated ticks included); after a first-run tick a client sends its inputs, confirms the ticks
 * whose inputs are final to the results gate and sets its tick rate (the catch-up's fast-forward drops most pictures).
 * @param game the game module that has just simulated a tick
 */
extern "C" void PcNetTickEnd(struct cGame* game)
{
    int t = PcRaceTick(), k;
    if (g.mode == kOff || !g.started || t < 0) {
        return;
    }
    pthread_mutex_lock(&g.mu);
    if (g.cli && PcSnapJoinJoining()) {
        pthread_mutex_unlock(&g.mu);    // round K12b: a joiner's own ticks (its commit replay) are not the session's
        return;
    }
    if (g.cli) {
        // round NC: SSX3_NET_SLOW's burn (a test), then the rollback's cost: consecutive re-simulated tick ends in a
        // frame are one re-simulated tick each (its render, point and update); the frame hook's exit to the first is
        // the restore and one update
        uint64_t now0;
        Burn(g.slowUs + (PcRollbackResimulating() ? 0 : g.slowFrameUs));
        now0 = PlatNetNowNs();
        if (PcRollbackResimulating() && sCo.hookNs) {
            if (sCo.resims) {
                const double dt = (double)(now0 - sCo.lastEndNs);
                sCo.tickNs = sCo.tickNs > 0.0 ? sCo.tickNs + (dt - sCo.tickNs) / 32.0 : dt;
            } else if (sCo.tickNs > 0.0) {
                double fix = (double)(now0 - sCo.hookNs) - sCo.tickNs;
                fix = fix > 0.0 ? fix : 0.0;
                sCo.fixNs = sCo.fixNs > 0.0 ? sCo.fixNs + (fix - sCo.fixNs) / 32.0 : fix;
            }
            sCo.lastEndNs = now0;
            sCo.resims++;
        } else if (!PcRollbackResimulating() && sCo.hookNs) {
            if (sCo.resims) {
                const uint64_t w = sCo.lastEndNs - sCo.hookNs + (uint64_t)(sCo.tickNs / 2);
                sCo.win.workNs += w;
                sCo.win.workN++;
                sCo.win.workMax = w > sCo.win.workMax ? w : sCo.win.workMax;
            }
            sCo.hookNs = 0;
            sCo.resims = 0;
        }
    }
    if (g.cli && g.cli->acc.slot < kNetMaxSlots) {
        // round NC: the local rider past the line at this tick's end, in its newest run (FinishNeutral)
        g.finTick[t % kNetRing] = t;
        g.finYes[t % kNetRing] = (unsigned char)PcNetGlueRiderFinished(game, g.cli->acc.slotRider[g.cli->acc.slot]);
    }
    if (g.cli && g.localFinish < 0 && !PcRollbackResimulating()
        && PcNetGlueRiderFinished(game, g.cli->acc.slotRider[g.cli->acc.slot < kNetMaxSlots ? g.cli->acc.slot : 0])) {
        g.localFinish = t;          // round N4B: SSX3_NET_DESYNC's "f+N" ticks count from here
        for (k = 0; k < 4; k++) {
            if (g.desyncRel[k] >= 0 && g.desync[k] < 0) {
                g.desync[k] = t + g.desyncRel[k];
                fprintf(stderr, "[net] client: SSX3_NET_DESYNC: our rider finished at race tick %d: the desync f+%d "
                        "is race tick %d\n", t, g.desyncRel[k], g.desync[k]);
            }
        }
    }
    for (k = 0; k < 4 && g.cli; k++) {
        // every run of the ticks from T until the desync is seen (a state that re-derives the position, a rail's,
        // can undo one move), at most 300 ticks
        if (g.desync[k] >= 0 && t >= g.desync[k] && t < g.desync[k] + 300 && (int)g.cli->st.desyncs <= k) {
            // a spectator (no slot) moves slot 0's rider: its resynchronisation's test (N1F)
            PcNetGluePerturb(game, g.cli->acc.slotRider[g.cli->acc.slot < kNetMaxSlots ? g.cli->acc.slot : 0]);
            if (!PcRollbackResimulating() && t == g.desync[k]) {
                g.desyncDone |= 1 << k;
                fprintf(stderr, "[net] client: SSX3_NET_DESYNC: our rider moved from race tick %d\n", t);
            }
        }
    }
    if (t > 0) {
        // not tick 0: the countdown's 180 AI ticks all have race tick 0, so its hash depends on when it was taken
        TickHash(game, t);
    }
    if (g.cli && !PcRollbackResimulating()) {
        PcNetClient* c = g.cli;
        int conf = c->confirmed < t ? c->confirmed : t, fast;
        unsigned int rb, fr, deep;
        PcRollbackOnlineStats(&rb, &fr, &deep);
        if (deep > g.tooDeep) {
            // a rollback the ring could not reach (the request's answer covers it: this is the backstop): the state
            // may part from the server's from that tick on, so the desync's recovery (DESIGN 4.6.3)
            g.tooDeep = deep;
            PcNetClientLostSync(c, conf + 1, PlatNetNowNs(), "a rollback past the ring");
        }
        if (g.sampleNs && (c->watchFrom < 0 || t < c->watchFrom)) {
            sCo.win.sendNs += PlatNetNowNs() - g.sampleNs;  // round NC: the send delay (sent at the tick's end)
            sCo.win.sendN++;
        }
        g.sampleNs = 0;
        if (sCo.opt != 0 && c->pendingRollback >= 0 && conf >= c->pendingRollback) {
            conf = c->pendingRollback - 1;  // round NC: a correction put off: the state from it on is not final
        }
        PcNetClientEndTick(c, t, PlatNetNowNs());
        HostSetVblankRate(c->state == kNetStarted ? c->rate : CareerByeRate(c));
        fast = c->state == kNetStarted && c->rate > 1.5;
        g.fastFrames += fast;
        sCo.drawn = !g.frozen && !(fast && (t + 1) % kFastDrawEvery != 0);     // round NC: the next tick's picture
        // round N3E: frozen (a recovery: the last picture shown stays), else the notice's first pictures are drawn,
        // else a hitch's catch-up draws one picture in kFastDrawEvery
        // round RJ: behind the loading screen, the cover's pictures (CoverFrame: one every coverPicMs)
        PcNetGlueDiscard(g.cover == 1 ? 1 + g.coverDraw
                                      : g.frozen || (g.recon != 1 && fast && t % kFastDrawEvery != 0));
        if (conf >= 0 && PcRaceAiTick(conf) >= 0) {
            PcRollbackConfirm(PcRaceAiTick(conf));
        }
        if (g.logEvery > 0 && t % g.logEvery == 0) {
            char line[1600];
            PcNetClientReport(c, line, sizeof line);
            fprintf(stderr, "[net] tick %d, rate %.3f, control %d: %s\n", t, c->rate, c->ctrl, line);
        }
        Faults(t);
    } else if (g.srv) {
        int i;
        FeatCount(game, t);         // round ACLOG: the achievements' counters (logging only; before the crossings too)
        RideCount(game, t);         // round R1: the riding time per slot (logging only; before this tick's crossings)
        for (i = 0; i < g.numSlots; i++) {
            if (!g.finished[i] && PcNetGlueRiderFinished(game, g.srv->cfg.slotRider[i])) {
                g.finished[i] = 1;
                if (sLog.numFinish < kPcInputLogFinish) {
                    PcInputLogFinish* x = &sLog.finish[sLog.numFinish++];   // round L4: the input log's
                    x->heat = PcNetMatchHeat() > 0 ? PcNetMatchHeat() : g.heat;   // (round SR1: the match's)
                    x->slot = i;
                    x->tick = t;
                    x->bot = g.srv->cl[i].autoMode != 0;
                }
                char res[60];
                fprintf(stderr, "[net] server: slot %d %s at race tick %d (%s; the bot drove %u ticks)%s\n", i,
                        FinishResult(g.srv->cfg.slotRider[i], res, sizeof res) && PcNetFinishClockOver()
                            ? "ran out of time" : "crossed the finish line", t,
                        g.srv->cl[i].autoMode ? "the bot driving" : "the player driving", g.srv->cl[i].botTicks, res);
            } else if (!g.finished[i] && PcNetLeaverOut(i)) {
                // round DR1: no crossing (the hub reads the line: the slot's result is the bot's, not the player's)
                g.finished[i] = 1;
                fprintf(stderr, "[net] server: slot %d is out at race tick %d: its player is gone, the event ended "
                        "without its rider (the bot drove %u ticks)\n", i, t, g.srv->cl[i].botTicks);
            }
        }
        for (i = g.numSlots; i < kNetMaxSlots; i++) {
            // round DR2: the computers' crossings (a Race's), so the lines alone prove a rider's place
            char res[60];
            if (!g.finished[i] && PcRaceHasComputer(i) && PcNetGlueRiderFinished(game, i)) {
                g.finished[i] = 1;
                FinishResult(i, res, sizeof res);
                fprintf(stderr, "[net] server: computer %d crossed the finish line at race tick %d%s\n", i, t, res);
            }
        }
        ViewerCrossings(t);         // round RP1: a version 1 log on another build
        if (g.logEvery > 0 && t % g.logEvery == 0 && !sLog.replay) {
            char line[1600];
            PcNetServerReport(g.srv, line, sizeof line);
            fprintf(stderr, "[net] tick %d: %s\n", t, line);
        }
    }
    pthread_mutex_unlock(&g.mu);
}

extern "C" int PcNetSlotAway(int slot, int tick)
{
    const PcNetFrameRec* f = NULL;
    if (slot < 0 || slot >= kNetMaxSlots || tick < 0 || (!g.srv && !g.cli)) {
        return -1;
    }
    pthread_mutex_lock(&g.mu);      // (the pump's thread takes frames into a client's log)
    if (sLog.replay) {
        f = tick < sLog.rp.ticks ? &sLog.rp.frames[tick] : NULL;
    } else {
        f = g.srv ? PcNetServerFrame(g.srv, tick) : PcNetClientFrame(g.cli, tick);
    }
    const int away = !f ? -1 : (f->flags[slot] & (kNetSlotAuto | kNetSlotAbsent)) == (kNetSlotAuto | kNetSlotAbsent);
    pthread_mutex_unlock(&g.mu);
    return away;
}

/** Round CTMDROP1 (pc/ctm/ctm.cpp): 1 when the dedicated server's slot @p slot went apart twice close together: the
 *  server never hands it back (session.cpp SrvCaughtUp), so a co-op career's world regroups. */
extern "C" int PcNetServerSlotApart(int slot)
{
    if (g.mode != kServer || !g.srv || slot < 0 || slot >= g.numSlots || slot >= kNetMaxSlots) {
        return 0;
    }
    pthread_mutex_lock(&g.mu);
    const int apart = g.srv->cl[slot].used && !g.srv->cl[slot].spectator && g.srv->cl[slot].desyncs >= 2;
    pthread_mutex_unlock(&g.mu);
    return apart;
}

/** Round CTMDROP1 (pc/ctm/ctm.cpp, an event's end): 1 when nothing has come from the dedicated server's slot @p slot for
 *  @p ms: a lost player, not one that has just finished and left. */
extern "C" int PcNetServerSlotLost(int slot, int ms)
{
    if (g.mode != kServer || !g.srv || slot < 0 || slot >= g.numSlots || slot >= kNetMaxSlots) {
        return 0;
    }
    pthread_mutex_lock(&g.mu);
    const PcNetServerClient* c = &g.srv->cl[slot];
    const int lost = !c->used || PlatNetNowNs() - c->lastInNs >= (uint64_t)ms * 1000000ull;
    pthread_mutex_unlock(&g.mu);
    return lost;
}

/** Round CTMDROP1 (pc/testctl.cpp's cut): this client's link cut both ways for @p ms from now (its conditioner on). */
extern "C" void PcNetTestCut(int ms)
{
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli && ms > 0) {
        g.cli->tr.sim.cutMs = ms;
        PcNetSimCut(&g.cli->tr, PlatNetNowNs());
    }
    pthread_mutex_unlock(&g.mu);
}

// ---- round H2: hub races (pc/net/nethub.h) --------------------------------------------------------------------------

namespace {

/** A hub session's fresh state: the last session's fields cleared, the boot's options and the data hash kept. */
void ResetForHub()
{
    if (g.pumpStarted) {
        g.quit = 1;
        pthread_join(g.pumpThread, NULL);   // (Finish set quit: it has left its loop, or leaves it now)
    }
    g.opened = g.loaded = g.announced = g.started = g.numSlots = 0;
    g.startNs = 0;
    g.lastClosed = g.lastBegun = -1;
    g.localFinish = -1;             // round N5: per race (the reload's watch-on and SSX3_NET_DESYNC's f+N read it)
    g.gapHeat = 0;                  // round HT1: per race
    g.heatSnap = 0;                 // round HD: per race
    for (int k = 0; k < 4; k++) {
        if (g.desyncDone >> k & 1) {
            g.desync[k] = g.desyncRel[k] = g.desyncHeat[k] = -1;   // (a test's desync is its first race's)
        }
    }
    g.unrollable = 0;
    g.srv = NULL;
    g.cli = NULL;
    g.game = NULL;
    memset(g.finished, 0, sizeof g.finished);
    memset(&sRide, 0, sizeof sRide);    // round R1: per race
    memset(&sFeat, 0, sizeof sFeat);    // round ACLOG: the same
    memset(g.loggedDesync, 0, sizeof g.loggedDesync);
    g.resyncing = 0;
    memset(g.pauseStep, 0, sizeof g.pauseStep);
    g.netNs = 0;
    g.netSent = g.netLost = g.netRecv = g.netResim = 0;
    g.netAckIn = 0;
    g.netDepth = 0;
    memset(g.netLoss, 0, sizeof g.netLoss);
    g.netLossAt = 0;
    g.recon = g.frozen = g.reconShown = 0;
    g.reconNs = 0;
    g.frozenFrames = g.fastFrames = g.tooDeep = 0;
    g.reconWhy = NULL;
    memset(g.chainNs, 0, sizeof g.chainNs);
    memset(g.chainMax, 0, sizeof g.chainMax);
    memset(g.chainN, 0, sizeof g.chainN);
    g.catchUpRing = g.maxReach = 0;
    g.snapRace = g.snapFrom = g.snapUntil = 0;  // round N4
    g.snapSeen = g.snapPend = -1;
    g.holdNs = 0;
    g.holdSkips = 0;
    g.notice = 0;
    g.goneNs = 0;
    g.quit = 0;
    g.failNs = 0;
    g.failText[0] = 0;
    g.refusal[0] = 0;
    g.hubFailed = 0;
    g.pumpStarted = 0;
    g.loadHold = 0;                 // round OL3: per race
    g.loadDoneNs = 0;
    g.loadDelaySaid = 0;
    g.cover = g.coverQuiet = 0;     // round RJ: per race
    g.coverPics = g.coverFrames = 0;
    g.coverPicNs = 0;
}

} // namespace

extern "C" int PcNetHubWanted(void)
{
    const char* e;
    if (((e = getenv("SSX3_SERVER")) && *e) || ((e = getenv("SSX3_CONNECT")) && *e)
        || ((e = getenv("SSX3_NET_TOKEN")) && *e)) {
        return 0;
    }
    if (!atoi(PcSettingOr("online", "0"))) {
        return 0;
    }
    // round RP3, tests only: SSX3_HUB_FAKE_ARMED=1 arms a Fake hub's process too (its Replays page watches in this
    // process: pc/hub/hubreplays.cpp); its race.ready has no connect token, so no race hand-off
    e = getenv("SSX3_HUB_FAKE_ARMED");
    return !strcmp(PlatSetting("online_hub"), "http") || (e && *e == '1' && !strcmp(PlatSetting("online_hub"), "fake"));
}

extern "C" int PcNetHubArmed(void)
{
    return g.armed;
}

extern "C" int PcNetHubConnect(const char* server, const unsigned char* token, int tokenBytes, int slot)
{
    const int spectator = slot == kNetSpectator || slot == -1;     // round SV1: a spectator's token (slot 0xFF)
    if (!g.armed || g.mode != kOff || !server || !token || tokenBytes != kSecTokenBytes
        || (!spectator && (slot < 0 || slot >= kNetMaxSlots)) || !PcSecAvailable()) {
        fprintf(stderr, "[net] hub: no race session (%s)\n", !g.armed ? "not armed: online_hub is not http at boot"
                : g.mode != kOff ? "a session runs" : !PcSecAvailable() ? "this build has no crypto" : "no token");
        return 0;
    }
    pthread_mutex_lock(&g.mu);
    ResetForHub();
    memcpy(g.hubToken, token, sizeof g.hubToken);
    g.hubTokenSet = 1;
    snprintf(g.hubAddr, sizeof g.hubAddr, "%s", server);
    g.addr = g.hubAddr;
    g.wantSlot = spectator ? -1 : slot;
    g.spectate = spectator || g.spectEnv;   // round SV1: (the accept says so too: the token decides)
    g.hub = 1;
    g.mode = kClient;
    pthread_mutex_unlock(&g.mu);
    if (spectator) {
        fprintf(stderr, "[net] hub: a race session to %s, a spectator\n", server);
    } else {
        fprintf(stderr, "[net] hub: a race session to %s, slot %d\n", server, slot);
    }
    return 1;
}

extern "C" int PcNetHubPoll(void)
{
    if (!g.hub) {
        return kPcNetHubIdle;
    }
    if (!g.hubFailed && g.mode == kClient && !g.loaded) {
        Frame(NULL);                // the hook's frame with no game: the data hash, the connect, the accept
    }
    if (g.hubFailed) {
        return kPcNetHubFailed;
    }
    if (g.mode != kClient) {
        return kPcNetHubIdle;
    }
    return g.started ? kPcNetHubRacing : g.loaded ? kPcNetHubLoad : kPcNetHubConnecting;
}

extern "C" const char* PcNetHubFailText(void)
{
    return g.failText[0] ? g.failText : "the online session failed";
}

extern "C" void PcNetHubReset(void)
{
    g.hubFailed = 0;
    g.hub = 0;
}

extern "C" int PcNetHubDataHash(unsigned int* hash)
{
    if (!g.armed) {
        return 0;
    }
    if (g.hashState == 0) {
        g.hashState = 1;            // the data hash on its thread now (the hub's calls carry it: TOKENS.md 5)
        if (pthread_create(&g.hashThread, NULL, HashThread, NULL) != 0) {
            HashThread(NULL);
        }
    }
    if (g.hashState != 2) {
        return 0;
    }
    *hash = g.dataHash;
    return 1;
}

static int LoadDelayed(uint64_t now);
static int LoadTestPercent(uint64_t now, int percent);

extern "C" void PcNetLoadProgress(int percent)
{
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli && !g.started && !g.cli->loaded) {
        // the pump sends it (every 250 ms); round OL3: 99 at most until the load is done (PcNetLoadHold: 101)
        percent = LoadTestPercent(PlatNetNowNs(), percent);
        g.cli->loadPct = percent < 0 ? 0 : percent > 99 ? 99 : percent;
    }
    pthread_mutex_unlock(&g.mu);
}

extern "C" int PcNetLoadGo(void)
{
    int why = -1;
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli && g.cli->haveGo) {
        why = g.cli->go.why;
    }
    pthread_mutex_unlock(&g.mu);
    return why;
}

extern "C" int PcNetLateJoin(void)
{
    pthread_mutex_lock(&g.mu);
    const int on = LateJoin(g.cli);
    pthread_mutex_unlock(&g.mu);
    return on;
}

extern "C" int PcNetCoverCatchUp(void)
{
    int on = 0;
    pthread_mutex_lock(&g.mu);
    PcNetClient* c = g.cli;
    if (g.coverOpt && g.cover == 0 && !g.failNs && LateJoin(c)) {
        on = 1;
        g.cover = 1;
        g.coverNs = PlatNetNowNs();
        g.coverPicNs = 0;
        g.coverPics = g.coverFrames = 0;
        g.coverQuiet = 0;
        fprintf(stderr, "[net] client: %s: the catch-up runs behind the loading screen (SYNCING), the sound effects "
                "muted, until the race runs at the server's present%s\n",
                c->acc.started ? "a rejoin" : c->late ? "a late start" : "loaded after the go",
                g.recon == 1 ? " (RECONNECTING... gives way to it)" : "");
        if (g.recon == 1) {
            g.recon = 0;            // (its notice is the loading screen's now: no RECONNECTED follows)
            g.frozen = 0;
            PcNetGlueDiscard(0);
        }
        SfxMute(1, "the catch-up behind the loading screen");
    }
    pthread_mutex_unlock(&g.mu);
    return on;
}

extern "C" int PcNetCatchUpCover(int* percent)
{
    int on = 0;
    *percent = -1;
    pthread_mutex_lock(&g.mu);
    const PcNetClient* c = g.cli;
    if (g.mode == kClient && c && g.cover == 1) {
        on = 1;
        if (g.started && c->state == kNetStarted) {
            const double server = PcNetClientServerTick(c, PlatNetNowNs());
            const int tick = PcRaceTick();
            if (server > 0.0 && tick >= 0) {
                const double f = (double)tick / server;
                *percent = f >= 0.99 ? 99 : f <= 0.0 ? 0 : (int)(f * 100.0);
            }
        }
    }
    pthread_mutex_unlock(&g.mu);
    return on;
}

extern "C" int PcNetLoadSyncing(int* leftMs, int* spanMs)
{
    int on = 0;
    *leftMs = *spanMs = 0;
    pthread_mutex_lock(&g.mu);
    const PcNetClient* c = g.cli;
    if (g.mode == kClient && c && c->haveGo && c->goLocalNs && c->loaded && !g.started) {
        uint64_t now = PlatNetNowNs();
        if (now < c->goLocalNs) {
            on = 1;
            *leftMs = (int)((c->goLocalNs - now) / 1000000ull);
            uint64_t from = c->goRecvNs && c->goRecvNs < c->goLocalNs ? c->goRecvNs : now;
            *spanMs = (int)((c->goLocalNs - from) / 1000000ull);
        }
    }
    pthread_mutex_unlock(&g.mu);
    return on;
}

extern "C" int PcNetLoadPings(int* pingMs, int maxSlots)
{
    int n = 0;
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli) {
        const PcNetClient* c = g.cli;
        n = c->load.numSlots < maxSlots ? c->load.numSlots : maxSlots;
        for (int i = 0; i < n; i++) {
            pingMs[i] = c->load.pingMs[i] == kNetNoPing ? -1 : (int)c->load.pingMs[i];
        }
    }
    pthread_mutex_unlock(&g.mu);
    return n;
}

extern "C" int PcNetLoadState(unsigned char* state, int maxSlots, int* deadlineMs, int* pingMs)
{
    int n = 0, i;
    *deadlineMs = -1;
    *pingMs = -1;
    pthread_mutex_lock(&g.mu);
    if (g.mode == kClient && g.cli) {
        const PcNetClient* c = g.cli;
        n = c->load.numSlots < maxSlots ? c->load.numSlots : maxSlots;
        for (i = 0; i < n; i++) {
            state[i] = c->load.state[i];
        }
        if (n && c->load.deadlineMs != kNetLoadNoDeadline) {
            // the time left as the server said it, less the time since (the screen counts down between messages)
            uint64_t since = (PlatNetNowNs() - c->loadNs) / 1000000ull;
            *deadlineMs = since < c->load.deadlineMs ? (int)(c->load.deadlineMs - since) : 0;
        }
        *pingMs = c->rttMs >= 0.0 ? (int)(c->rttMs + 0.5) : -1;
    }
    pthread_mutex_unlock(&g.mu);
    return n;
}

/**
 * Round OL3, a test: SSX3_NET_LOAD_DELAY=MS: this client's load counts as not done until MS after it began (a slow
 * loader: its loading screen holds, its LOADING stays below 100). @return 1 while delayed
 */
static int sDelayMs = -1;            ///< SSX3_NET_LOAD_DELAY (0: none)
static int sFreezePct = -1;          ///< round OL4: SSX3_NET_LOAD_FREEZE (-1: none)

static void LoadTestRead(void)
{
    if (sDelayMs < 0) {
        const char* e = getenv("SSX3_NET_LOAD_DELAY");
        sDelayMs = e && atoi(e) > 0 ? atoi(e) : 0;
        e = getenv("SSX3_NET_LOAD_FREEZE");
        sFreezePct = e && *e && atoi(e) >= 0 && atoi(e) <= 99 ? atoi(e) : -1;
    }
}

/**
 * Round OL4, the tests' slow loads: with SSX3_NET_LOAD_DELAY=MS the percent sent rises steadily to 99 over MS from the
 * load's start (a slower PC's load bar, still moving); SSX3_NET_LOAD_FREEZE=P instead stops the game's own percent at
 * P (a load that stalls there at once, held by the delay). @return the percent to send for the game's @p percent
 */
static int LoadTestPercent(uint64_t now, int percent)
{
    LoadTestRead();
    if (!sDelayMs || !g.loadNs) {
        return percent;
    }
    if (sFreezePct >= 0) {
        return percent < sFreezePct ? percent : sFreezePct;
    }
    uint64_t ms = (now - g.loadNs) / 1000000ull;
    int steady = ms >= (uint64_t)sDelayMs ? 99 : (int)(ms * 99 / (uint64_t)sDelayMs);
    return percent < steady ? percent : steady;
}

static int LoadDelayed(uint64_t now)
{
    LoadTestRead();
    if (!sDelayMs || now - g.loadNs >= (uint64_t)sDelayMs * 1000000ull) {
        return 0;
    }
    if (!g.loadDelaySaid) {
        g.loadDelaySaid = 1;
        fprintf(stderr, "[net] client: SSX3_NET_LOAD_DELAY: the load counts as done %d ms after it began\n", sDelayMs);
    }
    return 1;
}

extern "C" int PcNetLoadHold(void)
{
    int hold = 0;
    pthread_mutex_lock(&g.mu);
    PcNetClient* c = g.cli;
    if (g.mode == kClient && c && !g.started && !g.spectate && !g.resyncing && g.loaded && g.loadHold != 2
        && c->state == kNetAccepted && c->acc.slot < kNetMaxSlots && !c->acc.started) {
        uint64_t now = PlatNetNowNs();
        PcNetClientPoll(c, now);    // (SSX3_NET_PUMP=0: no pump runs during the load)
        if (c->state != kNetAccepted) {
            hold = 0;               // failed, or the server ended the race: the session's own way out follows
        } else if (LoadDelayed(now)) {
            hold = 1;
        } else {
            if (!c->loaded) {
                PcNetClientLoaded(c);
                g.loadDoneNs = now;
                g.loadHold = 1;
            }
            hold = !PcNetClientGoDue(c, now);
            if (!hold) {
                fprintf(stderr, "[net] client: the go: the loading screen is left %.0f ms after the load was done, "
                        "%.1f ms after the go's time (net clock %.3f s)\n", (now - g.loadDoneNs) / 1e6,
                        ((double)now - (double)c->goLocalNs) / 1e6, now / 1e9);
            }
        }
    }
    if (!hold && g.loadHold == 1) {
        g.loadHold = 2;
    }
    pthread_mutex_unlock(&g.mu);
    return hold;
}

// ---- round RP1: the replay viewer (pc/net/replayview.h) -------------------------------------------------------------

extern "C" void PcNetViewerInfo(PcReplayViewInfo* out)
{
    memset(out, 0, sizeof *out);
    out->stopTick = -1;
    if (!g.viewer) {
        return;
    }
    pthread_mutex_lock(&g.mu);
    const PcInputLog* L = &sLog.rp;
    out->loaded = g.loaded;
    out->ticks = L->ticks;
    out->heats = L->heats;
    out->heat = g.started ? g.heat : 0;
    out->ended = sView.ended;
    out->stopTick = sView.stopTick;
    out->checked = sView.strict || !sView.motion ? sLog.compared : sLog.motionCompared;
    snprintf(out->build, sizeof out->build, "%s", L->build);
    pthread_mutex_unlock(&g.mu);
}

extern "C" void PcNetViewerRestart(void)
{
    if (!g.viewer || !g.srv) {
        return;
    }
    pthread_mutex_lock(&g.mu);
    fprintf(stderr, "[replay] viewer: again from the start (at race tick %d; hashes compared %u)\n", PcRaceTick(),
            sLog.compared);
    if (sView.fast) {
        PcNetViewerFast(0);
    }
    PcRaceAbort();                  // a running race: back to the front end at its next frame (a finished one: the
                                    // caller's leave, race.cpp)
    g.started = g.announced = 0;
    g.loaded = 0;
    g.heat = 0;
    g.endDone = 0;
    g.lastClosed = g.lastBegun = -1;
    g.srv->lastClosed = -1;
    memset(g.finished, 0, sizeof g.finished);
    for (int i = 0; i < kNetMaxSlots; i++) {
        g.srv->cl[i].autoMode = 0;
        g.srv->cl[i].botTicks = 0;
    }
    sLog.heats = 0;
    sLog.numFinish = 0;
    sLog.compared = sLog.differ = sLog.motionCompared = sLog.motionDiffer = 0;
    sLog.firstBad = -1;
    sView.ended = 0;
    sView.stopTick = -1;
    sView.crossSeen = 0;
    sView.hashChanged = 0;
    sView.load = 1;
    HostSetVblankRate(1.0);
    pthread_mutex_unlock(&g.mu);
}

// ---- round RP3: the online hub's in-process view (nethub.h; pc/hub/hubreplays.cpp) ------------------------------

extern "C" int PcNetHubReplayOpen(const char* log, const char* names, int slot)
{
    if (!g.armed || g.mode != kOff || g.hub || sView.hub || !log || !*log || strlen(log) >= sizeof sView.log
        || (names && strlen(names) >= sizeof sView.names)) {
        fprintf(stderr, "[replay] hub: no view (%s)\n", !g.armed ? "not armed: online_hub is not http at boot"
                : g.mode != kOff || g.hub || sView.hub ? "a session runs" : "no log");
        return 0;
    }
    pthread_mutex_lock(&g.mu);
    ResetForHub();
    memset(&sView, 0, sizeof sView);
    sView.hub = 1;
    sView.stopTick = -1;
    sView.wantSlot = slot;
    snprintf(sView.log, sizeof sView.log, "%s", log);
    snprintf(sView.names, sizeof sView.names, "%s", names ? names : "");
    sLog.replay = sView.log;
    sLog.anyBuild = sLog.byMotion = 0;
    sLog.heats = sLog.numFinish = 0;
    sLog.endClosed = sLog.endTick = -1;
    sLog.compared = sLog.differ = sLog.motionCompared = sLog.motionDiffer = 0;
    sLog.firstBad = -1;
    g.heat = 0;
    g.endDone = 0;
    g.viewer = 1;
    g.addr = "viewer";
    g.mode = kServer;               // (a replay is the server's path, offline: no socket)
    pthread_mutex_unlock(&g.mu);
    PcReplayViewBegin();
    PlatInputSetNeutral(1);         // the game gets no input: the viewer reads the presses (as a viewer process's)
    fprintf(stderr, "[replay] hub: a view of %s (names %s, slot %d)\n", log, names && *names ? names : "none", slot);
    return 1;
}

extern "C" int PcNetHubReplayPoll(void)
{
    if (!sView.hub) {
        return kPcNetHubIdle;
    }
    if (!g.hubFailed && g.mode == kServer && !g.loaded) {
        Frame(NULL);                // the hook's frame with no game: the data hash, the log's open, the race's ask
    }
    if (g.hubFailed) {
        return kPcNetHubFailed;
    }
    if (g.mode != kServer) {
        return kPcNetHubIdle;
    }
    return g.started ? kPcNetHubRacing : g.loaded ? kPcNetHubLoad : kPcNetHubConnecting;
}

extern "C" int PcNetHubReplaying(void)
{
    return sView.hub;
}

extern "C" int PcNetHubReplayAgain(void)
{
    return sView.hub && sView.load;
}

extern "C" int PcNetHubReplayDesc(PcRaceDesc* out)
{
    if (!sView.hub || !g.srv || !out) {
        return 0;
    }
    *out = sView.desc;
    return 1;
}

extern "C" int PcNetHubReplaySlot(void)
{
    return sView.hub ? sView.slot : -1;
}

extern "C" int PcNetHubReplayEnd(void)
{
    if (!sView.hub) {
        return -1;
    }
    pthread_mutex_lock(&g.mu);
    if (sView.fast) {
        PcNetViewerFast(0);
    }
    Finish("the replay's end");     // the log freed (a refused one was freed at its refusal)
    g.mode = kOff;
    g.viewer = 0;
    g.hubFailed = 0;
    g.opened = g.loaded = g.started = 0;
    g.failText[0] = 0;
    sLog.replay = NULL;
    sLog.byMotion = 0;
    sView.hub = 0;
    sView.load = 0;
    pthread_mutex_unlock(&g.mu);
    PcRollbackOff();
    PcReplayViewEnd();
    PlatInputSetNeutral(0);
    HostSetVblankRate(1.0);
    fprintf(stderr, "[replay] hub: the view is over (outcome %d)\n", PcReplayViewOutcome());
    return PcReplayViewOutcome();
}

extern "C" int PcNetViewerSkipTarget(void)
{
    const PcInputLog* L = &sLog.rp;
    const int now = PcRaceTick();
    for (int i = 0; i < L->heats && i < kPcInputLogHeats; i++) {
        if (L->heatFirst[i] > now) {
            return L->heatFirst[i];
        }
    }
    return L->ticks;
}

extern "C" void PcNetViewerFast(int on)
{
    if (!g.viewer || on == sView.fast) {
        return;
    }
    pthread_mutex_lock(&g.mu);
    ViewerFast(on);
    pthread_mutex_unlock(&g.mu);
}
