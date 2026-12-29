// pc/net/rollback.cpp: whole-state rollback of the simulation and its sync test (online N0a, part 1;
// docs/online/ROLLBACK.md, DESIGN.md §4.2.3, §4.3, §4.3.1, RESIDENCY.md H1-H3). Host build only.
//
// The rollback set is the game's memory: the arena up to its high-water mark (the presentation pool above it is
// outside, host/plat/rollset.c), the game's own .data / .bss (between the link's markers), the scratchpad and the VU
// memory. A point is the set's state at the entry of a game frame (cGame::update, hook update_begin, after
// cSSXApp::preUpdate fed the pads). Two kinds of state stay live instead of being taken back:
//  - across the restore (put back right after it): what the interrupts and the I/O threads write, the pad cache, the
//    EE timer's counters (TIMER_ticks, libticks) and the file layer (requests, the CDVD driver and its callback
//    thread's stack); cAppMan::TimerTick / FracTick are replayed (below) and then put back;
//  - across the whole rollback (saved before the restore, put back after the re-simulation): presentation state the
//    re-simulation must not change, the stream manager and the hull-page table (RESIDENCY H2), the stream foci, the
//    tags of the streamed images and light pages, and the sound library's state (EA's snd globals and its heap): the
//    re-simulation's sound requests go to the restored copy and vanish with it. (BXrandom, kept live until round
//    N0A5, is in the set now: below.) The stream manager's buffers and the
//    sound system's stream / FIFO buffers come from the presentation pool (host/plat/rollset.c), outside the set.
//
// Points are kept as a ring of journal entries (SSX3_ROLLBACK_SNAP=journal, Linux: the soft-dirty pages written in a
// frame, their contents before it from a shadow copy; =compare: the same journal, the written pages found by comparing
// with the shadow) or of full copies (=copy, the default on both hosts since N0A2). A restore to point g applies the
// entries from the newest back to g, each page once (the oldest content wins), or copies point g back.
//
// The re-simulation replays frames, not ticks (DESIGN §4.3.1): for each frame g..now-1 it sets the frame's recorded
// cAppMan::TimerTick and frame counter (the AI reads it), runs cGame::update (hooks world_pages / stream_refresh skip
// the page work, H3; hook stream_pause repeats the frame's stream pause decision), adds any vblank delivered meanwhile
// to the live timer, rotates cGarbageMan's can when the frame's render did, puts the next frame's pads (the cInputPad
// objects as preUpdate left them) and cAppMan::Tick in place, and closes the point again (re-simulated frames journal
// too). It must end on the target tick. The sound thread is held meanwhile (host/plat/audio.c PlatAudioHold; a rollback
// waits for a frame where the thread is idle).
//
// The sync test (SSX3_SYNCTEST=K, GGPO's SyncTest): at every frame entry, once K ticks of the race are recorded, roll
// back K ticks and re-simulate to the present; every re-simulated tick's state hash (pc/net/statehash, all groups but
// rand.bx) must equal its first run's, and the frame must simulate as many ticks as before. A difference is logged
// with the tick and the groups ("SYNC TEST FAILED"); SSX3_SYNCTEST_FATAL=1 makes it fatal. SSX3_ROLLBACK=1 runs the
// machinery (pool, records, points) without rolling back: the reference for the rendered-identity check.
//
// Options (environment; developer and test modes, read once): SSX3_SYNCTEST=K (1..60), SSX3_ROLLBACK=1,
// SSX3_ROLLBACK_SNAP=journal|compare|copy, SSX3_SYNCTEST_FROM=S (the first cAI::CurrentAIState taking part, default 4:
// the countdown), SSX3_ROLLBACK_LOG=N (the cost summary every N frames, default 600; 0 none), SSX3_SYNCTEST_PAUSE=N
// (every Nth first-run frame pauses as a stream stall would: the sync test of paused frames), SSX3_SYNCTEST_BX=scramble
// (re-simulated frames start from a scrambled BXrandom: the hash must still match, the simulation never reading it).
//
// Round N0A3: in copy mode the point is copied on a worker thread while main waits for its next tick (the kernel's
// main-wait hook, host/plat/eekernel.c HostSetMainWaitHook; host/plat/rollset.c PlatSetCopyStart): the render is done
// by then, and the entry puts in what the main loop writes after the wait (the pads, cAppMan, the execution manager's
// waiting flag). SSX3_ROLLBACK_ASYNC=0 copies on main at the entry instead; SSX3_ROLLBACK_ASYNC_CHECK=1 compares each
// worker copy with the set at the entry (words outside the kept ranges that differ are logged). SSX3_SYNCTEST_DIFF=DIR
// (a diagnostic) compares the set after each re-simulated frame's update with its first run's at the same point and
// counts the words each frame's render changes: DIR/words.txt (per word: the count, the first frame, its depth in the
// re-simulation, the two values, the render's count), DIR/frames.txt (per re-simulated frame, the differing runs),
// DIR/diff.txt (the words that differ after whole rollbacks) and an arena dump (docs/online/ROLLBACK.md §7).
//
// The results gate (round N0F, docs/online/COVERAGE.md): the finish's game-flow change (cRaceHandler::OnUpdate's
// cGame::setState(kGFSM_Finishline), applied by the next frame's cGame::updateState) is held back while the tick that
// asked for it is not confirmed, so a predicted finish never starts the results; once confirmed, the frame that
// applies it is the first frame after that tick in every run (a rollback's re-simulation applies it there). On with
// rollback; SSX3_ROLLBACK_GATE=0 turns it off, SSX3_ROLLBACK_GATE_LAG=N makes the confirmed tick the newest one - N
// (default: K with the sync test, else 0; the online layer sets it with PcRollbackConfirm). SSX3_SYNCTEST_WRONG=N
// (the sync test's misprediction stand-in): every Nth rollback re-simulates with a wrong input (each pad held at its
// value from the frame before the window, as a prediction would), the next frame runs on from that state (a predicted
// frame), and the rollback after it goes back to the same point with the recorded input; its re-simulated ticks
// must match their first runs again, and the predicted frame's record takes the corrected hash.
//
// Round N0A4 (docs/online/ROLLBACK.md §11): the re-simulated tick's cost. In copy mode the arena's pages stay
// read-only from a race's first point until their first write (host/plat/rollset.c PlatSetProtectBegin; about 740 of
// 3,950 pages are written in a race): points copy, and restores put back, only the written pages (a page a point did
// not copy is put back from its contents before its first write). SSX3_ROLLBACK_SPLIT=0 copies the whole set;
// SSX3_ROLLBACK_SPLIT_CHECK=N (default 16) checks N read-only pages a frame against their hashes at the race's first
// point, and the sync test checks all of them at the race's end. A re-simulated frame's dropped render is lean
// (SSX3_ROLLBACK_LEAN, default 1; host/gfx GfxLean): the game's render code runs, the host's draw leaves build no
// geometry. Each rollback's parts are timed (the cost lines' "per re-simulated frame"). A session's fast-forward
// (PcRollbackCatchUp; SSX3_ROLLBACK_CATCHUP=T tests it) takes no points for ticks a rollback at its target could not
// reach. PcRollbackRequest answers whether the ring can serve the request (kPcRollbackOutOfRing: resynchronise).
//
// Round N0A5 (docs/online/ROLLBACK.md §12): BXrandom, the presentation's generator, is rolled back with the set and
// re-simulated (the re-simulated renders draw from it as the first runs did), so a correction leaves it as a run
// without the wrong prediction would have: drawing it in a predicted frame no longer shifts every later draw (a
// shattered tree's pieces, the particles). Each faithful re-simulated frame must start from its first run's value
// (counted, "starting from another BXrandom"); SSX3_SYNCTEST_BX=live keeps it live as parts 1-4 did. A re-simulation
// takes the points of its first two frames after the target, then of every second frame, and its last
// (SSX3_ROLLBACK_RESIM_POINTS=N, copy mode; 1: all); a point it skipped is stale, and a rollback to it starts a frame
// earlier. SSX3_SYNCTEST_DIFF leaves wrong re-simulations out and takes a correction's state as the frame's reference.
// Round N3D (docs/online/ROLLBACK.md section 14): lean points. With the split a point holds the set's other ranges and
// only the arena pages written since the race's first point (the split's conversion log, in its order); every other
// arena page is restored from the split's image. A point is ~4 MB, not a full copy's 22.7 MB, so the default ring fits
// a rendered 32-bit client (SSX3_ROLLBACK_LEAN_POINTS=0: full copies). Each point's buffer grows on demand. An online
// client turns rollback off at its race's end (PcRollbackOff): the results and the menus are local.
// Round RX (docs/online/ROLLBACK.md section 16): a cheaper re-simulated tick. A re-simulation takes the points of the
// two frames after its target (a later rollback's target is after the confirmed frontier, which is at or after this
// one's) and one in four at least, and the hash tick's a due snapshot wants (SSX3_ROLLBACK_RESIM_AHEAD / _RUN;
// SSX3_ROLLBACK_RESIM_POINTS=N: N0A5's rule). Its dropped render skips the walk of the world's cells (frustum_walk:
// what it lists only the render reads) and lists the lit instances its first run found, for the light cache's
// queries (SSX3_ROLLBACK_WALK=1 walks). Its ticks are hashed here only when the sync test or the hash file reads the
// hash.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "bx/execman.h"
#include "camera/camera.h"
#include "ealib/snd.h"
#include "input/inputpad.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/garbageman.h"
#include "replay/replay.h"
#include "render/ps2graphicsman.h"
#include "main/gamerender.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"

#include "../../host/gfx/nullgraphicsman.h"
#include "../../host/plat/arena.h"
#include "../../host/plat/audioout.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../ctm/ctm.h"
#include "../ctm/event.h"
#include "../ctm/world.h"
#include "../ctm/coop.h"
#include "../ctm/coopmission.h"
#include "../tracks/sim.h"
#include "format.h"
#include "match.h"
#include "freeride.h"
#include "marathon.h"
#include "podium.h"
#include "protocol.h"
#include "race.h"
#include "rollback.h"
#include "smooth.h"
#include "sndseam.h"
#include "statehash.h"

// (no <stdlib.h>: its int64_t is not the game headers' one; host/plat/cheats.cpp does the same)
extern "C" void PcHeapGuardTick(void);                         // pc/heapguard.cpp (round N11)
extern "C" void PcNetGlueMusicTrace(const char* why);          // pc/net/netglue.cpp (round MU)
extern "C" char* getenv(const char* name);
extern "C" int atoi(const char* s);
extern "C" void* malloc(unsigned int n);
extern "C" void* realloc(void* p, unsigned int n);
extern "C" void free(void* p);
extern "C" void* calloc(unsigned int n, unsigned int size);
extern "C" int atexit(void (*fn)(void));

void GfxSetLean(int on);                        // host/gfx/gfxdraw.h: the lean dropped frames (round N0A4)

extern void* PadCache;                          // the pad cache (cPadCache, 0x2EFC): the timer interrupt fills it
extern int cGarbageMan_mCurCan;                 // cGarbageMan::mCurCan: the can the render rotates once a frame
extern "C" volatile int TIMER_ticks;            // ealib: the EE timer interrupt's counters
extern "C" volatile int libticks;
extern "C" unsigned int BXrandom[6];            // bx/bxrandom.cpp: the presentation's generator (cBxPseudoRng)
// EA's sound libraries' static state in hostdata (the ELF's order): snd, then Pathfinder (PATHI_) and speech (SPCHI_),
// up to the file layer's first variable (gFileSysOpts in .data, gFileDevice in .bss).
extern "C" char sndss[], gFileDevice[];         // .bss: sndss .. the codec's CODANew / CODADelete, PATHI_players
extern "C" char SNDSYS_getopts_ret[], gFileSysOpts[];   // .data: SNDSYS_getopts_ret .. SPCHI_randomHistory, opcount
// EA's system tasks (the timer's subscribers: the sound service runs from them) and the synchronous task tick.
extern "C" char systemtasksubs[0x100];
extern "C" int SYNCTASK_runTick;
// The sound units' small data in hostdata (the ELF's .sdata, src/sound: gSSXAudio, the mix scalings, the subsystems'
// pointers, the long-air whoosh's flags, Pathfinder's hooks, the speech flags .. gMusicSys).
extern "C" char gSSXAudio[], gMusicSys[];
// Round FS1: the Pathfinder glue's tables (sound/bankmonitor's .bss, apart from the library's): pathxSND_players[24]
// (tPathPlayer*, 0x60 bytes) and pathxSND_banks[24] (tPathBank, 0x28 bytes each) right after it.
extern "C" char pathxSND_players[], pathxSND_banks[];
// EA's speech driver's globals that hostdata places after the file layer's (outside [SNDSYS_getopts_ret, gFileSysOpts))
extern "C" int SPCHI_initMagic, SPCHI_randomHistoryPos;
// The file layer's state (ealib: the async file requests, the STREAM and HLA request counters, the CDVD driver with its
// callback thread's stack): the loader and CDVD threads drive it.
extern "C" char gFileDevice[], hashcollision[];   // gFileDevice: the file device's control block (ealib/realfile/filesys.c)

namespace {

enum {
    kPage = 4096,
    kMaxDepth = 60,                 // SSX3_SYNCTEST's limit (ticks)
    kRing = 2 * kMaxDepth + 8,      // frame records and points: catch-up and paused frames make more frames than ticks
    kMaxRanges = 16,                // (round TN: 13 at most, with an imported track's page)
    kMaxKeep = 32,
    kPadBytes = 0x2A4,              // sizeof(cInputPad)
    kGroupBx = kStateHashGroupsPerRider * kStateHashRiders + 1,     // "rand.bx" (presentation: not compared)
    kMaxReports = 20,
    kMaxSnaps = 8,                  // round N4: SSX3_NET_SNAPS' limit
};

enum eSnap { kSnapJournal, kSnapCompare, kSnapCopy };
/** Where BXrandom lives in a rollback (SSX3_SYNCTEST_BX): in the set (round N0A5), or kept live as in parts 1-4. */
enum eBxMode { kBxSet, kBxLive, kBxScramble };

/** An exact byte range [lo, hi). */
struct sRange {
    unsigned int lo, hi;
    const char* what;
};

/** One game frame, as its first run saw it (recorded at its entry; sims / hash at its tick_end). */
/** Round RX: a lit instance of a first-run render's frustum lists, and the fields that must still hold to replay it. */
struct sLitRec {
    tInstanceRecord* inst;
    unsigned int rid;               // its m_RID, m_iFlags and m_pActiveNode then
    int flags;
    cInstanceNode* node;
    unsigned char view;             // the view's number in the frame's render
    unsigned char crossing;         // 1: instancescrossing, 0: instancesinside
};
const unsigned int kLitMax = 32;    // the light cache's entries (cWorldLightMan::LightCacheArray)

struct sFrameRec {
    int valid;
    const cAI* ai;                  // the race's AI (a rollback never crosses a race load)
    int aiTick, raceTick, aiState;
    int appTick;                    // cAppMan::Tick (the main loop raised it before the update)
    int timerTick;                  // cAppMan::TimerTick (the vblank interrupt's count)
    int frameCount;                 // the graphics manager's frame counter (DrawFrame)
    int renders;                    // the renders begun before it (round N0A3: one more at the next frame's: it had
                                    // one after its update)
    float fracTick;                 // cAppMan::FracTick (preUpdate's)
    int ready[2];                   // the cameras' bStreamIsReady at its entry (its render's: at the next entry)
    int readyUpdate[2];             // and at its update's end (stream_focus)
    int can;                        // cGarbageMan::mCurCan
    unsigned int bx[6];             // BXrandom: the update's presentation draws (crowds, particles) start from it
    unsigned char pads[2][kPadBytes];   // SSXApp->InputPads[0..1] as preUpdate left them
    int sims;                       // ticks the frame simulated (tick_end): 0 or 1
    int paused;                     // cGame::IsStreamPaused after it (a stream pause), set at the next frame's entry
    int pausedEnd;                  // round FS1: IsStreamPaused at its update's end (update_end; -1 not reached): the
                                    // update's own decision. The render's readiness check (cGame::render, IsReady) can
                                    // set the flag after an update that ticked: read at the next entry, that frame was
                                    // taken as paused and its re-simulation paused (the sync test: "the frame simulated
                                    // 0 ticks; its first run 1" at a camera's real stream stall)
    unsigned long long hash;        // the state hash at its tick_end
    unsigned int groups[kStateHashGroups];
    int finishTick;                 // the results gate: the AI tick that asked for kGFSM_Finishline (-1 none), at entry
    int state;                      // cGame::mCurrentStateID at entry (the transitions' log)
    int stale;                      // its point is an older timeline's: a re-simulation through it took none (round
                                    // N0A5, SSX3_ROLLBACK_RESIM_POINTS); a rollback to it starts a frame earlier
    // round RX: the lit instances (flag 0x4000) its first run's render found visible, view by view (frustum_walk):
    // a re-simulated render that skips the walk lists them, so the world light cache sees the first run's queries
    sLitRec lit[kLitMax];
    unsigned char litN;             // entries in lit
    unsigned char litViews;         // the views (FrustumIntersectors) its first run's render built
    unsigned char litFull;          // more lit instances than kLitMax (or views than 255): its re-simulation walks
};

/** A point's journal entry: the pages written during frame j, with their contents at point j. */
struct sJournal {
    unsigned int n, cap;
    unsigned int* page;             // the page's address; the range index in the low 12 bits' place is not needed:
    unsigned char* range;           // the set range each page belongs to (a page shared by two ranges is listed twice)
    char* data;                     // n × kPage bytes
};

/** Cost counters over a summary period. */
struct sCost {
    unsigned long long snapNs, snapMax, restoreNs, restoreMax, resimNs, resimMax, totalNs, totalMax;
    unsigned long long renderNs;    // the re-simulated frames' renders (round N0A3; in resimNs too)
    unsigned long long findNs, resetNs, bookNs, copyNs;    // a point's parts: find the written pages (pagemap read,
                                                            // or the compare), reset the tracking, bookkeeping, copies
    unsigned int frames, rollbacks, resimFrames, resimTicks, pages, pagesMax, renders;
    // round N0A4: a rollback's parts (restoreNs is the restore proper, keepNs the kept ranges' save / put back)
    unsigned long long keepNs, updateNs, hashNs, seamNs, resimPointNs;
    unsigned long long splitPages;  // the arena pages copied by points on main (the split)
    unsigned long long checked, checkNs;    // the static part's check: pages, time
};

/**
 * Round N4 (docs/online/ROLLBACK.md section 15): a snapshot of the chain, a copy of the lean point of the frame
 * entered after a race tick whose state hash the server confirmed (the other ranges, then the arena's written pages
 * convLog[0 .. pts)), and that tick's rebuilt pads (pc/net/race PcRaceSnapGet).
 */
struct sSnap {
    int raceTick;                   // 0: empty (no snapshot is of race tick 0: the countdown's)
    int aiTick;                     // the AI tick of the frame entered after it (the tick the restore runs next)
    int finishTick;                 // the results gate's finish tick at that entry
    unsigned int frame;             // round N4B: the ring's frame it is the entry of (the sound seam's start log)
    unsigned int pts;               // the arena pages it holds
    unsigned long long cap;         // its buffer's bytes
    char* buf;
    unsigned char pads[kPcRaceSnapBytes];
};

struct sRollback {
    int on;                         // -1 not read yet, 0 off, 1 on
    int depth;                      // the sync test's K (0: none)
    int snap;                       // eSnap
    int from;                       // the first AI state taking part
    int logEvery, fatal;
    int bxMode;                     // eBxMode: BXrandom in the set (default), or kept live (SSX3_SYNCTEST_BX)
    int testPause;                  // SSX3_SYNCTEST_PAUSE=N: every Nth first-run race frame pauses (a stall's stand-in)
    unsigned int pausedFrames;      // first-run frames paused (a stall, or the test's)
    int active;                     // the ring holds points of the current race
    unsigned int ring;              // the points kept: kRing (journal modes), K + 10 (copy mode; lean or full copies)
    int inResim;
    unsigned int resimFrame;        // the frame being re-simulated
    int resimSims;
    unsigned int frame;             // the next frame's number
    unsigned int base;              // the oldest frame with a point
    unsigned int cur;               // the current (first-run) frame
    const cAI* ai;
    sRange set[kMaxRanges];
    int nset;
    unsigned int setBytes, setPages;
    unsigned int pageBase[kMaxRanges];  // each range's first page index in the shadow / bitmap
    unsigned int tracked[kMaxRanges][2];    // the page-rounded ranges for the write tracking
    sRange keepA[kMaxKeep], keepB[kMaxKeep];
    int nkeepA, nkeepB;
    char* keepBuf;
    unsigned char* noteBuf;         // the noted presentation ranges' live values during a rollback (KeepNotes)
    unsigned int noteCap;
    int notes;
    unsigned int keepBytes;
    sFrameRec* rec;                 // kRing frame records (round N5: on the heap, 216 KB; allocated by Init when on)
    char* shadow;                   // journal modes: the set's pages at the newest point
    sJournal jr[kRing];
    char* copies[kRing];            // copy mode
    unsigned int* dirty;
    unsigned char* seen;
    sCost cost, total;
    unsigned int failures, bxDraws, reports, deferred;
    unsigned int careerSkipped;     // round K2: rollbacks not done across a career prompt's answer (PcCtmRollbackCrossesAnswer)
    unsigned int bxDiverged;        // re-simulated frames that started from another BXrandom than their first runs
    // round N0A3: copy mode's point copy on a worker thread while main waits for its next tick (SSX3_ROLLBACK_ASYNC)
    int async;                      // 1: on (the default in copy mode)
    int resimRender;                // SSX3_ROLLBACK_RENDER (default 1): re-simulated frames run their render too
    int walk;                       // SSX3_ROLLBACK_WALK=1 (round RX: 0 by default): their dropped renders walk the
                                    // world's cells (frustum_walk)
    unsigned int walksSkipped;      // re-simulated renders' walks skipped (FrustumIntersector, a view each)
    unsigned int walksKept;         // and walked (the first run's lit instances not recorded: litFull, a new view)
    unsigned int litReplayed, litDropped;   // lit instances listed in skipped walks; not (the record changed)
    unsigned int resimViews;        // the views the re-simulated render has built so far
    int hashLines;                  // SSX3_STATE_HASH (statehash.cpp's reading): the hash file's corrected lines
    unsigned int hashSkipped;       // re-simulated ticks not hashed here (round RX: nothing reads the hash)
    int lean;                       // SSX3_ROLLBACK_LEAN (default 1, round N0A4): their dropped frames build no
                                    // geometry (host/gfx GfxLean)
    int resimPoints;                // SSX3_ROLLBACK_RESIM_POINTS=N (round N0A5; copy mode): a re-simulation takes the
                                    // points of its first two frames after the start, of every Nth, and its last (1:
                                    // every one; the journal's); 0 (round RX's default): resimAhead and resimRun's
    int resimAhead;                 // SSX3_ROLLBACK_RESIM_AHEAD (round RX, default 2): the frames after the target
                                    // whose points a re-simulation takes (the likeliest next targets)
    int resimRun;                   // SSX3_ROLLBACK_RESIM_RUN (round RX, default 4): and one point in this many frames
                                    // at least (a stale run, and so a rollback's walk back, stays shorter)
    unsigned int target;            // the rollback's target frame (its tick's; TargetPoint may start before it)
    unsigned int resimSkipped, staleTargets;    // points a re-simulation did not take; frames rollbacks moved back
    unsigned int resimTaken, staleStarts, snapPoints;   // points re-simulations took; rollbacks started before their
                                    // target (a stale point there); points taken for a snapshot's hash tick
    int reachMin;                   // PcRollbackRingTicks' answers in a race (round RX: the session's hold): smallest
    unsigned long long reachSum;    // their sum and number (the mean)
    unsigned int reachN;
    int renderBias;                 // the renders begun by re-simulations (not first runs)
    int inRender;                   // a re-simulated frame's render runs
    int asyncCheck;                 // SSX3_ROLLBACK_ASYNC_CHECK=1: each worker copy compared with the set at the entry
    int asyncPending;               // a worker copy was started for frame asyncFor
    unsigned int asyncFor;
    unsigned int asyncRange[kMaxRanges][2];
    unsigned int asyncUsed, asyncMissed, asyncBad;      // points from a worker copy; points copied on main instead;
                                                        // words the check found different outside the kept ranges
    unsigned long long asyncCopyNs;                     // the worker's copy time
    const char* diffDir;            // SSX3_SYNCTEST_DIFF=DIR: the state a re-simulation does not reproduce
    char* diffRef;                  // the set at the newest point, before the restore
    unsigned short* diffCount;      // per word of the set: the rollbacks after which it differed
    unsigned int diffRollbacks;
    // SSX3_SYNCTEST_DIFF, per frame (round N0A3): each re-simulated frame's update against its first run's
    char* diffEnd[kRing];           // the first run's set at a frame's update_end (slot f % ring)
    unsigned int diffEndOf[kRing];  // the frame + 1 whose update_end the slot holds (0: none)
    unsigned int diffCur;           // the first-run frame + 1 being updated (0: none)
    unsigned short* diffRender;     // per word: first-run frames whose render (update_end .. next entry) changed it
    unsigned short* diffResim;      // per word: re-simulated frames whose update ended it unlike its first run
    unsigned int* diffFirst;        // per word: the first frame + 1 a re-simulated update ended it differently
    unsigned char* diffDepth;       // per word: that frame's depth in its re-simulation (j - g)
    unsigned int* diffVal;          // per word: the re-simulated and the first-run value then
    unsigned char* diffKept;        // per word: 1 inside a kept range (its live value is not the re-simulation's)
    FILE* diffLog;                  // DIR/frames.txt: per re-simulated frame, the differing words' runs
    unsigned int diffLogged, diffGroup;
    int gate;                       // the results gate on (SSX3_ROLLBACK_GATE, default 1)
    int gateLag;                    // SSX3_ROLLBACK_GATE_LAG: the confirmed tick is the newest - this (-1: K)
    int confirmed;                  // the newest confirmed AI tick (PcRollbackConfirm, or the lag's stand-in)
    int confirmedSet;               // PcRollbackConfirm was called: the lag's stand-in is off
    int finishTick;                 // the AI tick that asked for kGFSM_Finishline (-1 none); frame records keep it
    int held;                       // the state the gate holds back during the current update (0 none)
    int lastState;                  // cGame::mCurrentStateID at the last update's end (the transitions' log)
    unsigned int holds, releases, releasesResim, transitions;
    unsigned int gateLate;          // first-run frames at the gate's release tick whose finish tick was not confirmed
    int gateOnly;                   // PcRollbackGateOnly: the results gate without a ring (the server, spectators)
    int gateAiTick;                 // gate only: the AI tick of the last frame's entry (-1: outside a race)
    // round N0A4: the set's static part (copy mode, SSX3_ROLLBACK_SPLIT, default on): the arena's pages are read-only
    // until their first write in the race (host/plat/rollset.c PlatSetProtectBegin); points copy and restores put back
    // only the written ones
    int split;
    unsigned int arenaPages, hasWords;
    unsigned int* dyn;              // per arena page: written since the race's first point
    char* image;                    // per arena page: its contents before that first write
    unsigned int* convLog;          // the arena pages in the order of their first writes
    unsigned int* has[kRing];       // per point: the arena pages it copied (the others: its contents are the image's)
    unsigned int convStart;         // PlatSetConversions when the worker's copy started
    // round N3D (ROLLBACK.md section 14): lean points. With the split a point holds the set's other ranges, then the
    // arena's written pages packed in the order of their first writes (convLog), no room for the read-only rest: a
    // point of Snow Jam's race is about 4 MB, not 22.7. Each point's buffer grows on demand.
    // SSX3_ROLLBACK_LEAN_POINTS=0 keeps full copies (the arena at its own offsets, as before).
    int packed;                     // 1: lean points (the split on, SSX3_ROLLBACK_LEAN_POINTS not 0)
    int packedWanted;               // SSX3_ROLLBACK_LEAN_POINTS (default 1)
    unsigned int otherBytes;        // a lean point's first part: the set's ranges after the arena, packed
    unsigned int capPages[kRing];   // a lean point's room for arena pages
    unsigned int pts[kRing];        // the arena pages a lean point holds: convLog[0 .. pts)
    unsigned int* ordOf;            // per arena page: its place in convLog (~0u: not written yet)
    unsigned int ordKnown;          // the convLog entries ordOf covers
    unsigned long long ringBytes, ringPeak;     // the points' buffers now, and at most (the race's)
    unsigned int* pageHash;         // per arena page: its hash at the first point (the static part's check)
    unsigned int checkPages, checkNext, staticBad;  // SSX3_ROLLBACK_SPLIT_CHECK pages checked a frame (round robin)
    int wrong;                      // SSX3_SYNCTEST_WRONG=N: every Nth rollback re-simulates with a wrong input
    int inWrong;                    // the current re-simulation is the wrong one
    int wrongPending;               // the next rollback is the correction (back to wrongG)
    unsigned int wrongG, wrongF;    // the wrong rollback's first frame, and the frame that ran on from its state
    unsigned int wrongCount, wrongRollbacks, wrongTicks, wrongDiffer, wrongFixed, wrongSkipped;
    int onlineDepth;                // PcRollbackOnline: the ring's depth for an online client (0: not online)
    int request;                    // PcRollbackRequest: the AI tick to roll back to at the next frame (-1 none)
    int fence;                      // round OF1 PcRollbackFence: the ring ends at the next frame's entry
    unsigned int fences, fenceFrames;   // fences taken; first-run frames with no point while the sections settled
    int fenced;                     // round FR: the ring was ended by a fence (the next ring is a free ride's restart)
    int fenceSnap;                  // round FR: the AI tick before a restarted ring's first point, to keep (-1 none)
    unsigned int fencedLost;        // round FR: corrections asked while a fence had ended the ring (logged)
    unsigned int lateLost;          // round PQ: corrections asked after the ring ended at the finish line (logged)
    int inOnline;                   // the current re-simulation is an online correction
    unsigned int onlineRollbacks, onlineFrames, onlineTooDeep;
    unsigned int requestDropped;    // round HD: requests a ring's end dropped (Deactivate)
    unsigned int preRing;           // round HD: requests for AI tick 0 served from the ring's first point
    int catchUpUntil;               // PcRollbackCatchUp: no points for ticks a rollback from this tick cannot reach
    unsigned int catchUpSkipped;    // points not taken (the fast-forward), and the last one's AI tick
    int catchUpLast;
    // round N4 (ROLLBACK.md section 15): the hash-confirmed snapshot chain of an online client
    int snapMax;                    // SSX3_NET_SNAPS: snapshots kept (default 3; 0: none, a desync reloads the race)
    int snapEvery;                  // SSX3_NET_SNAP_EVERY: seconds between them (default 5), in race ticks
    sSnap snaps[kMaxSnaps];
    unsigned int snapTaken, snapMissed, snapRestores, snapDropped;
    unsigned long long snapBytes, snapNs, snapMaxNs;    // the buffers; the copies' time (sum, max)
};

sRollback s = {-1};

unsigned long long Now()
{
    return HostMonotonicNs();
}

const char* SnapName(int m)
{
    return m == kSnapJournal ? "journal" : m == kSnapCompare ? "compare" : "copy";
}

/** The frame record of frame @p f (the ring's slot). */
sFrameRec& Rec(unsigned int f)
{
    return s.rec[f % kRing];
}

cNullGraphicsMan* Gfx()
{
    return static_cast<cNullGraphicsMan*>(static_cast<cGraphicsMan*>(GrMan));
}

void AddRange(sRange* list, int* n, int max, unsigned int lo, unsigned int hi, const char* what)
{
    if (hi <= lo)
        return;
    if (*n == max)
        HostFatal("rollback", "too many ranges (%s)", what);
    list[*n].lo = lo;
    list[*n].hi = hi;
    list[*n].what = what;
    (*n)++;
}

template <class T> void AddObject(sRange* list, int* n, const T* p, unsigned int bytes, const char* what)
{
    unsigned int a = (unsigned int)(unsigned long)p;
    AddRange(list, n, kMaxKeep, a, a + bytes, what);
}

void Summary(const char* when);

void DiffWrite();

void AtExit()
{
    if (s.on > 0)
        Summary("at exit");
    if (s.on > 0 && s.diffDir)
        DiffWrite();
}

void Init()
{
    const char* e;
    s.on = 0;
    s.depth = (e = getenv("SSX3_SYNCTEST")) ? atoi(e) : 0;
    if (s.depth < 0 || s.depth > kMaxDepth)
        HostFatal("rollback", "SSX3_SYNCTEST=%d: 0..%d ticks", s.depth, kMaxDepth);
    s.request = -1;
    if (s.depth == 0 && !s.onlineDepth && !((e = getenv("SSX3_ROLLBACK")) && atoi(e)))
        return;
    if (!PlatPresPoolOn())
        HostFatal("rollback", "the presentation pool is off (SSX3_PRES_POOL=0): hull pages would be in the game heap");
    // full copies on both hosts (round N0A2, ROLLBACK.md §8: on Linux the journal's clear_refs walk made its frame-time
    // p99 worse than the copy's); SSX3_ROLLBACK_SNAP=journal / compare for comparisons
    s.snap = kSnapCopy;
    if ((e = getenv("SSX3_ROLLBACK_SNAP")) && *e)
        s.snap = !strcmp(e, "copy") ? kSnapCopy : !strcmp(e, "compare") ? kSnapCompare : kSnapJournal;
    s.from = (e = getenv("SSX3_SYNCTEST_FROM")) ? atoi(e) : AIS_Countdown;
    s.logEvery = (e = getenv("SSX3_ROLLBACK_LOG")) ? atoi(e) : 600;
    s.fatal = (e = getenv("SSX3_SYNCTEST_FATAL")) ? atoi(e) : 0;
    s.testPause = (e = getenv("SSX3_SYNCTEST_PAUSE")) ? atoi(e) : 0;
    s.bxMode = !(e = getenv("SSX3_SYNCTEST_BX")) ? kBxSet : !strcmp(e, "scramble") ? kBxScramble
             : !strcmp(e, "live") ? kBxLive : kBxSet;
    s.diffDir = (e = getenv("SSX3_SYNCTEST_DIFF")) && *e ? e : 0;
    s.async = s.snap == kSnapCopy && !((e = getenv("SSX3_ROLLBACK_ASYNC")) && *e && !atoi(e));
    s.asyncCheck = (e = getenv("SSX3_ROLLBACK_ASYNC_CHECK")) ? atoi(e) : 0;
    s.resimRender = !((e = getenv("SSX3_ROLLBACK_RENDER")) && *e && !atoi(e));
    s.lean = !((e = getenv("SSX3_ROLLBACK_LEAN")) && *e && !atoi(e));
    s.walk = (e = getenv("SSX3_ROLLBACK_WALK")) && *e && atoi(e);
    s.hashLines = (e = getenv("SSX3_STATE_HASH")) && *e && *e != '0';
    s.resimPoints = s.snap != kSnapCopy ? 1 : (e = getenv("SSX3_ROLLBACK_RESIM_POINTS")) && atoi(e) > 0 ? atoi(e) : 0;
    s.resimAhead = (e = getenv("SSX3_ROLLBACK_RESIM_AHEAD")) && atoi(e) > 0 ? atoi(e) : 2;
    s.resimRun = (e = getenv("SSX3_ROLLBACK_RESIM_RUN")) && atoi(e) > 0 ? atoi(e) : 4;
    s.gate = (e = getenv("SSX3_ROLLBACK_GATE")) && *e ? atoi(e) : 1;
    s.gateLag = (e = getenv("SSX3_ROLLBACK_GATE_LAG")) && *e ? atoi(e) : -1;
    s.wrong = (e = getenv("SSX3_SYNCTEST_WRONG")) ? atoi(e) : 0;
    s.split = s.snap == kSnapCopy && !((e = getenv("SSX3_ROLLBACK_SPLIT")) && *e && !atoi(e));
    s.packedWanted = !((e = getenv("SSX3_ROLLBACK_LEAN_POINTS")) && *e && !atoi(e));
    s.checkPages = (e = getenv("SSX3_ROLLBACK_SPLIT_CHECK")) && *e ? (unsigned int)atoi(e) : 16;
    s.catchUpUntil = (e = getenv("SSX3_ROLLBACK_CATCHUP")) && *e ? atoi(e) : 0;
    s.finishTick = -1;
    s.lastState = -1;
    s.snapMax = (e = getenv("SSX3_NET_SNAPS")) && *e ? atoi(e) : 3;
    s.snapMax = s.snapMax < 0 ? 0 : s.snapMax > kMaxSnaps ? kMaxSnaps : s.snapMax;
    s.snapEvery = 60 * ((e = getenv("SSX3_NET_SNAP_EVERY")) && atoi(e) > 0 ? atoi(e) : 5);
    if (!s.rec && !(s.rec = (sFrameRec*)calloc(kRing, sizeof *s.rec)))
        HostFatal("rollback", "no memory for the frame records (%u bytes)", (unsigned int)(kRing * sizeof *s.rec));

    s.on = 1;
    static int atExitSet;                   // (again after PcRollbackOff: once)
    if (!atExitSet++)
        atexit(AtExit);
    HostLog("rollback", "on: sync test %d ticks, snapshots %s%s, from AI state %d", s.depth, SnapName(s.snap),
            s.async ? " (on a worker thread while main waits)" : "", s.from);
}

/** The rollback set and the kept-live ranges for the race whose world is @p game's (at activation). */
void BuildRanges(cGame* game)
{
    unsigned int lo, hi, poolLo, poolHi, top, data[4][2];
    int i, n;
    s.nset = 0;
    PlatArenaRange(&lo, &hi);
    PlatPresPoolRange(&poolLo, &poolHi);
    top = ((PlatArenaHighWater() + kPage - 1) & ~(kPage - 1)) + 0x100000;   // + 1 MB for the race's growth
    top = top < poolLo ? top : poolLo;
    AddRange(s.set, &s.nset, kMaxRanges, lo, top, "arena");
    n = PlatGameDataRanges(data, 4);
    for (i = 0; i < n; i++)
        AddRange(s.set, &s.nset, kMaxRanges, data[i][0], data[i][1], "game data");
    AddRange(s.set, &s.nset, kMaxRanges, 0x70000000u, 0x70004000u, "scratchpad");
    AddRange(s.set, &s.nset, kMaxRanges, 0x11000000u, 0x11010000u, "VU memory");
    PcRaceRollRange(&lo, &hi);              // the per-rider AIrand streams of a descriptor race (pc/net/race.cpp)
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "race streams");
    PcNetFreeRideRollRange(&lo, &hi);       // round OF1: the free ride's riders' locations and committed sections
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "free ride");
    PcNetFormatRollRange(&lo, &hi);         // round OM1a: a Showoff's AUTO spells and frozen scores (none else)
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "showoff");
    PcNetMatchRollRange(&lo, &hi);          // round OL1a: a match's heats (each rider's results), its end
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "match");
    PcNetMarathonRollRange(&lo, &hi);       // round MR: a Marathon run's riders' path attachments
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "marathon");
    PcTracksRollRange(&lo, &hi);            // round TN: an imported track's behaviours (pc/tracks/sim.h)
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "track");
    PcCtmRollRange(&lo, &hi);               // round K1: a career segment's reward streams, its commits (pc/ctm)
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "career");
    PcCtmWorldRollRange(&lo, &hi);          // round K2: a career world segment's pools, location, boundary (pc/ctm)
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "career world");
    PcCtmEventRollRange(&lo, &hi);          // round K3: a career event segment's heats (pc/ctm/event.cpp)
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "career event");
    PcCtmCoopRollRange(&lo, &hi);           // round K9: a co-op career world's award banks (pc/ctm/coop.cpp)
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "career co-op");
    PcCtmMissionRollRange(&lo, &hi);        // round K10: a co-op world's Big Challenge banks (pc/ctm/coopmission.cpp)
    AddRange(s.set, &s.nset, kMaxRanges, lo, hi, "career missions");
    s.setBytes = s.setPages = 0;
    for (i = 0; i < s.nset; i++) {
        s.tracked[i][0] = s.set[i].lo & ~(kPage - 1u);
        s.tracked[i][1] = (s.set[i].hi + kPage - 1) & ~(kPage - 1u);
        s.pageBase[i] = s.setPages;
        s.setPages += (s.tracked[i][1] - s.tracked[i][0]) / kPage;
        s.setBytes += s.set[i].hi - s.set[i].lo;
    }
    // kept live across the restore: what the interrupts write
    s.nkeepA = s.nkeepB = 0;
    AddObject(s.keepA, &s.nkeepA, (const char*)PadCache, 0x2EFC, "pad cache");
    AddObject(s.keepA, &s.nkeepA, &TIMER_ticks, 4, "TIMER_ticks");
    AddObject(s.keepA, &s.nkeepA, &libticks, 4, "libticks");
    // (round N0A3: from the file device's control block, which the file thread writes, not from pFileDeviceMem)
    AddRange(s.keepA, &s.nkeepA, kMaxKeep, (unsigned int)(unsigned long)gFileDevice,
             (unsigned int)(unsigned long)hashcollision, "file layer");
    // the sound subsystem (pc/net/sndseam.cpp): its heap objects are in the pool; its globals stay live, put back
    // before the re-simulation, which may run a mispredicted sound call against them
    AddRange(s.keepA, &s.nkeepA, kMaxKeep, (unsigned int)(unsigned long)sndss, (unsigned int)(unsigned long)gFileDevice,
             "snd .bss");
    AddRange(s.keepA, &s.nkeepA, kMaxKeep, (unsigned int)(unsigned long)SNDSYS_getopts_ret,
             (unsigned int)(unsigned long)gFileSysOpts, "snd .data");
    AddObject(s.keepA, &s.nkeepA, systemtasksubs, sizeof systemtasksubs, "system tasks");
    AddObject(s.keepA, &s.nkeepA, &SYNCTASK_runTick, 4, "sync task tick");
    AddRange(s.keepA, &s.nkeepA, kMaxKeep, (unsigned int)(unsigned long)gSSXAudio,
             (unsigned int)(unsigned long)(gMusicSys + 4), "snd .sdata");
    // round FS1: the Pathfinder players' and banks' tables, which the music's stream players fill and empty in the
    // render's audio update: restored, a voice the live PATH layer keeps (PATHI_players, in snd .bss) pointed at a
    // player slot the restore had emptied (MODES_ONLINE.md 12.7: the music crash in cSongInstance::GetStreamHandle)
    AddRange(s.keepA, &s.nkeepA, kMaxKeep, (unsigned int)(unsigned long)pathxSND_players,
             (unsigned int)(unsigned long)(pathxSND_banks + 24 * 0x28), "Pathfinder players");
    AddRange(s.keepA, &s.nkeepA, kMaxKeep, (unsigned int)(unsigned long)&SPCHI_initMagic,
             (unsigned int)(unsigned long)(&SPCHI_randomHistoryPos + 1), "speech .data");
    if (sndgs.mm && (unsigned int)(unsigned long)sndgs.mm < s.set[0].hi)
        AddObject(s.keepA, &s.nkeepA, (const char*)sndgs.mm, (unsigned int)sndgs.mm->heapsize, "snd heap");
    // kept live across the whole rollback: presentation and sound
    cWorldCache* wc = game->World ? game->World->m_pWorldCache : 0;
    if (wc && wc->m_pSharedCacheTable) {
        AddObject(s.keepB, &s.nkeepB, &wc->m_StreamMan, sizeof wc->m_StreamMan, "stream manager");
        AddRange(s.keepB, &s.nkeepB, kMaxKeep, (unsigned int)(unsigned long)&wc->m_uiNumHullPage,
                 (unsigned int)(unsigned long)(&wc->m_iTouchStaleAge + 1), "hull page table");
        AddObject(s.keepB, &s.nkeepB, &wc->m_WorldView.m_StreamFocus[0], sizeof wc->m_WorldView.m_StreamFocus,
                  "stream foci");
        for (i = kBxStreamData_Image; i <= kBxStreamData_LightPage; i++) {
            const tWorldCacheDataTable& t = wc->m_pSharedCacheTable->m_pCacheTable[i];
            AddObject(s.keepB, &s.nkeepB, t.m_pDataTag, t.m_uiNumTag * sizeof *t.m_pDataTag, "streamed tags");
        }
    }
    if (s.bxMode != kBxSet)                 // (parts 1-4: kept live, each re-simulated frame from its first run's)
        AddObject(s.keepB, &s.nkeepB, BXrandom, sizeof(unsigned int) * 6, "BXrandom");
    // the riders' surface-sound state, which the sound callbacks of cSSXAudio::Update write in the render
    // (HandleGlide / HandleAIGlide / HandleCarve: the glide loop restarts when the surface differs from LastSnowType),
    // and their wipeout sounds' handles, which the seamed wipeout calls store (soundsys.cpp cSSXAudio_WipeoutSlide /
    // WipeoutTumble / StopWipeoutSlide): a replayed call does not write them again
    for (i = 0; i < game->AI->NumberOfRidersAllocated && i < 6; i++) {
        if (const cRider* r = game->AI->Riders[i]) {
            AddRange(s.keepB, &s.nkeepB, kMaxKeep, (unsigned int)(unsigned long)&r->LastMotionType[0],
                     (unsigned int)(unsigned long)(&r->LastSnowType[1] + 1), "rider sound state");
            AddRange(s.keepB, &s.nkeepB, kMaxKeep, (unsigned int)(unsigned long)&r->mWipeoutSlideHandle,
                     (unsigned int)(unsigned long)(&r->mWipeoutTumbleHandle + 1), "rider wipeout sounds");
        }
    }
    s.keepBytes = 0;
    for (i = 0; i < s.nkeepA; i++)
        s.keepBytes += s.keepA[i].hi - s.keepA[i].lo;
    for (i = 0; i < s.nkeepB; i++)
        s.keepBytes += s.keepB[i].hi - s.keepB[i].lo;
    free(s.keepBuf);
    s.keepBuf = (char*)malloc(s.keepBytes);
    if (!s.keepBuf)
        HostFatal("rollback", "out of host memory (kept ranges, %u bytes)", s.keepBytes);
    HostLog("rollback", "set: %d ranges, %.1f MB (arena %#x..%#x); kept live: %d + %d ranges, %u KB", s.nset,
            s.setBytes / 1048576.0, s.set[0].lo, s.set[0].hi, s.nkeepA, s.nkeepB, s.keepBytes / 1024);
}

/** Saves (@p save) or puts back the kept ranges @p list into / from keepBuf at @p off; returns the next offset. */
unsigned int Keep(const sRange* list, int n, unsigned int off, int save)
{
    for (int i = 0; i < n; i++) {
        unsigned int len = list[i].hi - list[i].lo;
        if (save)
            memcpy(s.keepBuf + off, (const void*)(unsigned long)list[i].lo, len);
        else
            memcpy((void*)(unsigned long)list[i].lo, s.keepBuf + off, len);
        off += len;
    }
    return off;
}

/**
 * Saves (@p save) or puts back the presentation ranges the render noted in game memory (host/plat/rollset.c
 * PlatPresNote: the light halos' occlusion), into / from noteBuf: kept live like keepB.
 */
void KeepNotes(int save)
{
    const unsigned int* addr;
    const unsigned char* bytes;
    int n = PlatPresNotes(&addr, &bytes);
    if (save && s.noteCap < (unsigned int)n * 255u) {
        s.noteCap = (unsigned int)n * 255u + 4096u;
        s.noteBuf = (unsigned char*)realloc(s.noteBuf, s.noteCap);
        if (!s.noteBuf)
            HostFatal("rollback", "out of host memory (%u bytes of noted ranges)", s.noteCap);
    }
    s.notes = save ? n : s.notes;
    unsigned int off = 0;
    for (int i = 0; i < s.notes; i++) {
        if (save)
            memcpy(s.noteBuf + off, (const void*)(unsigned long)addr[i], bytes[i]);
        else
            memcpy((void*)(unsigned long)addr[i], s.noteBuf + off, bytes[i]);
        off += bytes[i];
    }
}

/** The shadow / bitmap index of page @p page of set range @p r. */
unsigned int PageIndex(int r, unsigned int page)
{
    return s.pageBase[r] + (page - s.tracked[r][0]) / kPage;
}

/** Copies page @p page of range @p r from @p src to the live memory, the bytes inside the range only. */
void PutPage(int r, unsigned int page, const char* src)
{
    unsigned int a = page > s.set[r].lo ? page : s.set[r].lo;
    unsigned int b = page + kPage < s.set[r].hi ? page + kPage : s.set[r].hi;
    memcpy((void*)(unsigned long)a, src + (a - page), b - a);
}

/** Copies the whole set (exact ranges) to @p dst, packed. */
void CopySet(char* dst)
{
    for (int i = 0; i < s.nset; i++) {
        memcpy(dst, (const void*)(unsigned long)s.set[i].lo, s.set[i].hi - s.set[i].lo);
        dst += s.set[i].hi - s.set[i].lo;
    }
}

/** SSX3_SYNCTEST_DIFF: counts the set's words that differ from @p ref (a CopySet image) after a re-simulation. */
void DiffCount(const char* ref)
{
    unsigned int w = 0;
    s.diffRollbacks++;
    for (int i = 0; i < s.nset; i++) {
        const unsigned int* live = (const unsigned int*)(unsigned long)s.set[i].lo;
        unsigned int n = (s.set[i].hi - s.set[i].lo) / 4;
        for (unsigned int k = 0; k < n; k++, w++, ref += 4)
            if (live[k] != *(const unsigned int*)ref && s.diffCount[w] < 0xFFFF)
                s.diffCount[w]++;
        ref += (s.set[i].hi - s.set[i].lo) & 3;
    }
}

/** SSX3_SYNCTEST_DIFF's per-frame walk: the run of differing words that DiffWord extends (DIR/frames.txt). */
struct sDiffRuns {
    unsigned int lo, hi, runs;
    int len;
    char line[4096];
};

/** SSX3_SYNCTEST_DIFF: one differing word (index @p w, address @p a); @p resim null: the render's, else frame j's. */
void DiffWord(unsigned int w, unsigned int a, unsigned int live, unsigned int ref, sDiffRuns* resim, unsigned int j,
              unsigned int d)
{
    if (s.diffKept[w])
        return;
    if (!resim) {
        if (s.diffRender[w] < 0xFFFF)
            s.diffRender[w]++;
        return;
    }
    if (s.diffResim[w] < 0xFFFF)
        s.diffResim[w]++;
    if (!s.diffFirst[w]) {
        s.diffFirst[w] = j + 1;
        s.diffDepth[w] = (unsigned char)(d < 255 ? d : 255);
        s.diffVal[2 * w] = live;
        s.diffVal[2 * w + 1] = ref;
    }
    if (a == resim->hi) {
        resim->hi = a + 4;
        return;
    }
    if (resim->hi && resim->len < (int)sizeof resim->line - 40)
        resim->len += snprintf(resim->line + resim->len, sizeof resim->line - resim->len, " %x-%x", resim->lo,
                               resim->hi);
    resim->lo = a;
    resim->hi = a + 4;
    resim->runs++;
}

/** Calls DiffWord for each word of the set that differs from the packed image @p ref; returns their number. */
unsigned int DiffWalk(const char* ref, sDiffRuns* resim, unsigned int j, unsigned int d)
{
    unsigned int w = 0, n = 0;
    for (int i = 0; i < s.nset; i++) {
        const char* live = (const char*)(unsigned long)s.set[i].lo;
        unsigned int len = s.set[i].hi - s.set[i].lo, words = len / 4;
        for (unsigned int k = 0; k < words; k += 256) {
            unsigned int m = words - k < 256 ? words - k : 256;
            if (!memcmp(live + k * 4, ref + k * 4, m * 4))
                continue;
            for (unsigned int q = k; q < k + m; q++) {
                unsigned int a, b;
                memcpy(&a, live + q * 4, 4);
                memcpy(&b, ref + q * 4, 4);
                if (a != b && !s.diffKept[w + q]) {
                    DiffWord(w + q, s.set[i].lo + q * 4, a, b, resim, j, d);
                    n++;
                }
            }
        }
        w += words;
        ref += len;
    }
    return n;
}

/** SSX3_SYNCTEST_DIFF: the words the render of first-run frame @p f changed (its update_end .. the next entry). */
void DiffRender(unsigned int f)
{
    unsigned int slot = f % s.ring;
    if (s.diffEndOf[slot] == f + 1)
        DiffWalk(s.diffEnd[slot], 0, 0, 0);
}

/** SSX3_SYNCTEST_DIFF: re-simulated frame @p j (depth @p d) against its first run, at its update_end. */
void DiffResim(unsigned int j, unsigned int d)
{
    static sDiffRuns r;
    unsigned int slot = j % s.ring;
    if (s.diffEndOf[slot] != j + 1)
        return;
    r.lo = r.hi = r.runs = 0;
    r.len = 0;
    r.line[0] = 0;
    unsigned int n = DiffWalk(s.diffEnd[slot], &r, j, d);
    if (r.hi && r.len < (int)sizeof r.line - 40)
        r.len += snprintf(r.line + r.len, sizeof r.line - r.len, " %x-%x", r.lo, r.hi);
    if (n && s.diffLog && s.diffLogged < 200000) {
        s.diffLogged++;
        fprintf(s.diffLog, "f %u d %u n %u runs %u:%s\n", j, d, n, r.runs, r.line);
    }
}

/** SSX3_SYNCTEST_DIFF: DIR/diff.txt (runs of differing words: lo hi max-count range) and an arena dump. */
void DiffWrite()
{
    char path[512];
    snprintf(path, sizeof path, "%s/diff.txt", s.diffDir);
    FILE* f = fopen(path, "w");
    if (!f || !s.diffCount)
        return;
    fprintf(f, "# rollbacks %u\n", s.diffRollbacks);
    unsigned int w = 0;
    for (int i = 0; i < s.nset; i++) {
        unsigned int n = (s.set[i].hi - s.set[i].lo) / 4, k = 0;
        while (k < n) {
            if (!s.diffCount[w + k]) {
                k++;
                continue;
            }
            unsigned int a = k, mx = 0;
            while (k < n && s.diffCount[w + k]) {
                mx = s.diffCount[w + k] > mx ? s.diffCount[w + k] : mx;
                k++;
            }
            fprintf(f, "%#x %#x %u %s\n", s.set[i].lo + a * 4, s.set[i].lo + k * 4, mx, s.set[i].what);
        }
        w += n;
    }
    fclose(f);
    // DIR/words.txt: per differing word (a re-simulated update ended it unlike its first run): address, range, the
    // count, the first frame, its depth, the values then (re-simulated, first run), the render's count
    snprintf(path, sizeof path, "%s/words.txt", s.diffDir);
    if ((f = fopen(path, "w")) != 0 && s.diffResim) {
        w = 0;
        for (int i = 0; i < s.nset; i++) {
            unsigned int n = (s.set[i].hi - s.set[i].lo) / 4;
            for (unsigned int k = 0; k < n; k++)
                if (s.diffResim[w + k] || s.diffRender[w + k])
                    fprintf(f, "%#x %d %u %u %u %#x %#x %u\n", s.set[i].lo + k * 4, i, s.diffResim[w + k],
                            s.diffFirst[w + k] ? s.diffFirst[w + k] - 1 : 0, s.diffDepth[w + k], s.diffVal[2 * (w + k)],
                            s.diffVal[2 * (w + k) + 1], s.diffRender[w + k]);
            w += n;
        }
        fclose(f);
    }
    if (s.diffLog)
        fclose(s.diffLog);
    s.diffLog = 0;
    PlatArenaDump(s.diffDir);
}

/** Copies a packed CopySet image back over the set. */
void PutSet(const char* src)
{
    for (int i = 0; i < s.nset; i++) {
        memcpy((void*)(unsigned long)s.set[i].lo, src, s.set[i].hi - s.set[i].lo);
        src += s.set[i].hi - s.set[i].lo;
    }
}

/**
 * A word hash of the arena page @p p (the static part's check): round SP's four FNV-1a lanes (fork issue #30), now
 * host/plat's PlatPageHash (round ST: the ring's start hashes the arena on four threads, PlatPageHashes).
 */
unsigned int PageHash(unsigned int p)
{
    return PlatPageHash((const void*)(unsigned long)(s.set[0].lo + p * kPage));
}

/**
 * Checks @p n static arena pages (not written in the race: read-only) against their hashes at the race's first
 * point, round robin; a difference means a write the protection did not see (a restore would not take it back).
 */
void StaticCheck(unsigned int n)
{
    unsigned long long t0 = Now();
    for (unsigned int i = 0; i < n && s.split && s.arenaPages; i++) {
        unsigned int p = s.checkNext++ % s.arenaPages;
        if (s.dyn[p / 32] & (1u << (p % 32)))
            continue;
        s.cost.checked++;
        if (PageHash(p) != s.pageHash[p] && s.staticBad++ < 20) {
            HostLog("rollback", "STATIC PAGE CHANGED: %#x (not written through the protection)",
                    s.set[0].lo + p * kPage);
            if (s.fatal)
                HostFatal("rollback", "SSX3_SYNCTEST_FATAL: a static page changed");
        }
    }
    s.cost.checkNs += Now() - t0;
}

/** The arena pages a lean point holds room for, and its bytes. */
unsigned long long PackedBytes(unsigned int pages)
{
    return s.otherBytes + (unsigned long long)pages * kPage;
}

/**
 * Round N3D: lean point @p slot's buffer with room for at least @p pages arena pages (what it holds is kept). It grows
 * by a quarter more, at least 64 pages, so a race's slow growth reallocates each buffer a few times only.
 */
char* PackedRoom(unsigned int slot, unsigned int pages)
{
    if (pages <= s.capPages[slot] && s.copies[slot])
        return s.copies[slot];
    unsigned int cap = pages + pages / 4 + 64;
    if (cap > s.arenaPages)
        cap = s.arenaPages > pages ? s.arenaPages : pages;
    char* p = (char*)realloc(s.copies[slot], (unsigned int)PackedBytes(cap));
    if (!p)
        HostFatal("rollback", "out of host memory (a lean point of %u pages; the ring %.1f MB)", cap,
                  s.ringBytes / 1048576.0);
    s.ringBytes += PackedBytes(cap) - (s.copies[slot] ? PackedBytes(s.capPages[slot]) : 0);
    s.ringPeak = s.ringBytes > s.ringPeak ? s.ringBytes : s.ringPeak;
    s.copies[slot] = p;
    s.capPages[slot] = cap;
    return p;
}

/** ordOf for the arena pages written up to now (convLog's new entries). */
void SyncOrd()
{
    for (unsigned int n = PlatSetConversions(); s.ordKnown < n; s.ordKnown++)
        s.ordOf[s.convLog[s.ordKnown]] = s.ordKnown;
}

/** A lean point: the other ranges, then the arena's written pages convLog[0 .. n) (n: up to now). */
void PackedCopy(unsigned int f)
{
    unsigned int slot = f % s.ring, n = PlatSetConversions();
    char* dst = PackedRoom(slot, n);
    for (int i = 1; i < s.nset; i++) {
        memcpy(dst, (const void*)(unsigned long)s.set[i].lo, s.set[i].hi - s.set[i].lo);
        dst += s.set[i].hi - s.set[i].lo;
    }
    s.cost.splitPages += PlatSetCopyPages(dst, s.set[0].lo, s.convLog, 0, n);
    s.pts[slot] = n;
}

/** Puts lean point @p g back: the other ranges; each written arena page from the point when it holds it, else from
 * its contents before its first write (written after the point: it had them then). */
void PackedPutFrom(const char* src, unsigned int have)
{
    unsigned int n = PlatSetConversions();
    for (int i = 1; i < s.nset; i++) {
        memcpy((void*)(unsigned long)s.set[i].lo, src, s.set[i].hi - s.set[i].lo);
        src += s.set[i].hi - s.set[i].lo;
    }
    for (unsigned int i = 0; i < n; i++) {
        unsigned int p = s.convLog[i];
        const char* from = i < have ? src + (unsigned long)i * kPage : s.image + (unsigned long)p * kPage;
        memcpy((void*)(unsigned long)(s.set[0].lo + p * kPage), from, kPage);
    }
}

/** Puts lean point @p g back (PackedPutFrom). */
void PackedPut(unsigned int g)
{
    PackedPutFrom(s.copies[g % s.ring], s.pts[g % s.ring]);
}

/** Round N4: forgets the snapshots of race tick @p from on (their buffers stay for the next ones). */
void SnapDrop(int from, const char* why)
{
    unsigned int n = 0;
    for (int i = 0; i < kMaxSnaps; i++)
        if (s.snaps[i].raceTick > 0 && s.snaps[i].raceTick >= from) {
            s.snaps[i].raceTick = 0;
            n++;
        }
    s.snapDropped += n;
    if (n)
        HostLog("rollback", "online: %u snapshot%s from race tick %d dropped (%s)", n, n == 1 ? "" : "s", from, why);
}

/** Round N4: the newest snapshot (0: none). */
sSnap* SnapNewest()
{
    sSnap* best = 0;
    for (int i = 0; i < kMaxSnaps; i++)
        if (s.snaps[i].raceTick > 0 && (!best || s.snaps[i].raceTick > best->raceTick))
            best = &s.snaps[i];
    return best;
}

/** Point @p f's copy: the set, or with the split the other ranges and the arena's written pages. */
void PointCopy(unsigned int f)
{
    char* dst = s.copies[f % s.ring];
    if (s.packed) {
        PackedCopy(f);
        return;
    }
    if (!s.split) {
        CopySet(dst);
        return;
    }
    s.cost.splitPages += PlatSetCopyDynamic(dst, s.set[0].lo, s.set[0].hi, s.dyn, s.has[f % s.ring]);
    dst += s.set[0].hi - s.set[0].lo;
    for (int i = 1; i < s.nset; i++) {
        memcpy(dst, (const void*)(unsigned long)s.set[i].lo, s.set[i].hi - s.set[i].lo);
        dst += s.set[i].hi - s.set[i].lo;
    }
}

/** Puts point @p g back: the set, or with the split the other ranges and the arena's written pages (from the point
 * when it copied them, else from their contents before their first write, which they had at the point). */
void PointPut(unsigned int g)
{
    const char* src = s.copies[g % s.ring];
    if (s.packed) {
        PackedPut(g);
        return;
    }
    if (!s.split) {
        PutSet(src);
        return;
    }
    const unsigned int* has = s.has[g % s.ring];
    for (unsigned int w = 0; w < s.hasWords; w++) {
        unsigned int bits = s.dyn[w];
        while (bits) {
            unsigned int b = (unsigned int)__builtin_ctz(bits), p = w * 32 + b;
            bits &= bits - 1;
            const char* from = (has[w] >> b & 1 ? src : s.image) + (unsigned long)p * kPage;
            memcpy((void*)(unsigned long)(s.set[0].lo + p * kPage), from, kPage);
        }
    }
    src += s.set[0].hi - s.set[0].lo;
    for (int i = 1; i < s.nset; i++) {
        memcpy((void*)(unsigned long)s.set[i].lo, src, s.set[i].hi - s.set[i].lo);
        src += s.set[i].hi - s.set[i].lo;
    }
}

/**
 * The written pages since the last call (journal modes) into s.dirty, the tracking reset for the next call.
 * @param resetAt  if not null, receives the time (Now) between the find and the reset
 * @return the number of pages
 */
unsigned int WrittenPages(unsigned long long* resetAt = 0)
{
    unsigned int n = 0;
    if (s.snap == kSnapJournal) {
        int got = PlatWrittenPagesIn(s.tracked, s.nset, s.dirty, s.setPages * 2);
        if (resetAt)
            *resetAt = Now();
        if (got < 0 || PlatWrittenPagesReset() < 0)
            HostFatal("rollback", "write tracking unavailable (SSX3_ROLLBACK_SNAP=compare or copy)");
        return (unsigned int)got;
    }
    for (int r = 0; r < s.nset; r++)        // compare: the pages that differ from the shadow
        for (unsigned int p = s.tracked[r][0]; p < s.tracked[r][1]; p += kPage)
            if (memcmp((const void*)(unsigned long)p, s.shadow + (unsigned long)PageIndex(r, p) * kPage, kPage))
                s.dirty[n++] = p;
    if (resetAt)
        *resetAt = Now();
    return n;
}

/** Makes room for @p n pages in journal entry @p j. */
void JournalReserve(sJournal& j, unsigned int n)
{
    if (n <= j.cap)
        return;
    j.cap = n > 2 * j.cap ? n : 2 * j.cap;
    j.page = (unsigned int*)realloc(j.page, j.cap * sizeof *j.page);
    j.range = (unsigned char*)realloc(j.range, j.cap);
    j.data = (char*)realloc(j.data, (unsigned long)j.cap * kPage);
    if (!j.page || !j.range || !j.data)
        HostFatal("rollback", "out of host memory (journal, %u pages)", j.cap);
}

/**
 * Closes point @p f: the journal entry of frame f - 1 (the pages it wrote, with their contents at point f - 1, the
 * shadow then following the live pages), or a full copy at point f. Its four parts are timed apart (sCost).
 */
void ClosePoint(unsigned int f)
{
    unsigned long long t0 = Now(), t1 = t0, t2 = t0, t3 = t0;
    unsigned int pages = 0;
    if (s.snap == kSnapCopy) {
        PointCopy(f);
    } else {
        sJournal& j = s.jr[(f - 1) % kRing];
        unsigned int n = WrittenPages(&t1);
        t2 = Now();
        j.n = 0;
        JournalReserve(j, n * 2);           // a page shared by two ranges is listed twice
        for (unsigned int i = 0; i < n; i++)
            for (int r = 0; r < s.nset; r++)
                if (s.dirty[i] >= s.tracked[r][0] && s.dirty[i] < s.tracked[r][1]) {
                    j.page[j.n] = s.dirty[i];
                    j.range[j.n++] = (unsigned char)r;
                }
        t3 = Now();
        for (unsigned int i = 0; i < j.n; i++) {
            char* shadowPage = s.shadow + (unsigned long)PageIndex(j.range[i], j.page[i]) * kPage;
            memcpy(j.data + (unsigned long)i * kPage, shadowPage, kPage);       // the page at point f - 1
            memcpy(shadowPage, (const void*)(unsigned long)j.page[i], kPage);   // the shadow follows the live page
        }
        pages = j.n;
    }
    unsigned long long t4 = Now(), dt = t4 - t0;
    if (s.snap == kSnapCopy) {
        s.cost.copyNs += dt;
    } else {
        s.cost.findNs += t1 - t0;
        s.cost.resetNs += t2 - t1;
        s.cost.bookNs += t3 - t2;
        s.cost.copyNs += t4 - t3;
    }
    s.cost.snapNs += dt;
    s.cost.snapMax = dt > s.cost.snapMax ? dt : s.cost.snapMax;
    s.cost.pages += pages;
    s.cost.pagesMax = pages > s.cost.pagesMax ? pages : s.cost.pagesMax;
}

/** Restores the set to point @p g from the newest point @p f (journal: entries g .. f - 1, each page once). */
void RestorePoint(unsigned int g, unsigned int f)
{
    if (s.snap == kSnapCopy) {
        PointPut(g);
        return;
    }
    memset(s.seen, 0, (s.setPages + 7) / 8);
    unsigned int n = WrittenPages();        // written since point f (normally none): back to the shadow
    for (unsigned int i = 0; i < n; i++)
        for (int r = 0; r < s.nset; r++)
            if (s.dirty[i] >= s.tracked[r][0] && s.dirty[i] < s.tracked[r][1])
                PutPage(r, s.dirty[i], s.shadow + (unsigned long)PageIndex(r, s.dirty[i]) * kPage);
    for (unsigned int t = g; t < f; t++) {
        const sJournal& j = s.jr[t % kRing];
        for (unsigned int i = 0; i < j.n; i++) {
            unsigned int k = PageIndex(j.range[i], j.page[i]);
            if (s.seen[k / 8] & (1 << (k % 8)))
                continue;
            s.seen[k / 8] |= (unsigned char)(1 << (k % 8));
            const char* old = j.data + (unsigned long)i * kPage;
            PutPage(j.range[i], j.page[i], old);
            memcpy(s.shadow + (unsigned long)k * kPage, old, kPage);
        }
    }
    WrittenPages();                         // the restore's own writes: the shadow already holds them
}

/** The offset of address @p a in a packed CopySet image (~0u: outside the set). */
unsigned int SetOffset(unsigned int a)
{
    unsigned int off = 0;
    for (int i = 0; i < s.nset; i++) {
        if (a >= s.set[i].lo && a < s.set[i].hi)
            return off + (a - s.set[i].lo);
        off += s.set[i].hi - s.set[i].lo;
    }
    return ~0u;
}

/**
 * Round N3D: the place of address @p a in lean point @p slot (0: not in it: outside the set, or an arena page the
 * point does not hold, which still has its contents of then). Bytes from there on to the page's end, or to the range's
 * end, are contiguous.
 */
char* PackedAt(unsigned int slot, unsigned int a)
{
    if (a >= s.set[0].lo && a < s.set[0].hi) {
        SyncOrd();
        unsigned int ord = s.ordOf[(a - s.set[0].lo) / kPage];
        return ord < s.pts[slot] ? s.copies[slot] + PackedBytes(ord) + (a & (kPage - 1)) : 0;
    }
    unsigned int off = 0;
    for (int i = 1; i < s.nset; i++) {
        if (a >= s.set[i].lo && a < s.set[i].hi)
            return s.copies[slot] + off + (a - s.set[i].lo);
        off += s.set[i].hi - s.set[i].lo;
    }
    return 0;
}

/** Copies live [@p lo, @p lo + @p bytes) into point @p f's copy (a range inside one set range). */
void PatchCopy(unsigned int f, const void* lo, unsigned int bytes)
{
    char* dst = s.copies[f % s.ring];
    if (s.packed) {
        for (unsigned int a = (unsigned int)(unsigned long)lo, end = a + bytes, n; a < end; a += n) {
            n = kPage - (a & (kPage - 1));
            n = n < end - a ? n : end - a;
            char* at = PackedAt(f % s.ring, a);
            if (at)
                memcpy(at, (const void*)(unsigned long)a, n);
        }
        return;
    }
    unsigned int off = SetOffset((unsigned int)(unsigned long)lo);
    if (off != ~0u && SetOffset((unsigned int)(unsigned long)lo + bytes - 1) == off + bytes - 1)
        memcpy(dst + off, lo, bytes);
}

/** True when address @p a lies in a kept range or a noted one (its value in a point does not matter). */
bool InKept(unsigned int a)
{
    for (int i = 0; i < s.nkeepA; i++)
        if (a >= s.keepA[i].lo && a < s.keepA[i].hi)
            return true;
    for (int i = 0; i < s.nkeepB; i++)
        if (a >= s.keepB[i].lo && a < s.keepB[i].hi)
            return true;
    const unsigned int* addr;
    const unsigned char* bytes;
    int n = PlatPresNotes(&addr, &bytes);
    for (int i = 0; i < n; i++)
        if (a >= addr[i] && a < addr[i] + bytes[i])
            return true;
    return false;
}

/**
 * True while frame entries at AI tick @p aiTick need no point: a fast-forward (PcRollbackCatchUp) to a tick more than
 * the ring's reach ahead, so no rollback from there could reach them.
 */
bool CatchingUp(int aiTick)
{
    return s.catchUpUntil > 0 && aiTick < s.catchUpUntil - (int)(s.ring - 2);
}

/**
 * The kernel's main-wait hook (HostSetMainWaitHook; on the main thread, under the kernel lock): main waits for its
 * next tick, so the frame's render is done and the set already holds the next point's state, but for what the main
 * loop writes before the next entry (AsyncFinish puts that in). The worker copies the next frame's point meanwhile.
 */
void MainWaits()
{
    if (!s.active || s.inResim)
        return;
    if (s.resimRender)
        PcSndSeamUpdateEnd();               // the frame's render is done: its sound calls are all recorded
    if (!s.async || s.asyncPending || CatchingUp(s.ai->AITick))
        return;
    s.convStart = PlatSetConversions();     // (before the worker reads the bits: later first writes, AsyncFinish)
    if (s.packed) {                         // round N3D: the other ranges, then convLog[0 .. convStart)
        unsigned int slot = s.frame % s.ring;
        PlatSetCopyStartPages(PackedRoom(slot, s.convStart + 16), s.asyncRange + 1, s.nset - 1, s.set[0].lo,
                              s.convLog, s.convStart);
    } else {
        PlatSetCopyStart(s.copies[s.frame % s.ring], s.asyncRange, s.nset, s.split ? s.dyn : 0,
                         s.split ? s.has[s.frame % s.ring] : 0);
    }
    s.asyncPending = 1;
    s.asyncFor = s.frame;
}

/** Waits for a pending worker copy. @return true when it holds frame @p f's point (to be finished) */
bool AsyncWait(unsigned int f)
{
    if (!s.asyncPending)
        return false;
    s.asyncCopyNs += PlatSetCopyWait();
    s.asyncPending = 0;
    return s.asyncFor == f;
}

/** SSX3_ROLLBACK_ASYNC_CHECK on lean point @p f: the words unlike the set at the entry (kept ranges aside). */
void AsyncCheckPacked(unsigned int f)
{
    unsigned int slot = f % s.ring;
    for (int r = 0; r < s.nset; r++) {
        unsigned int len = s.set[r].hi - s.set[r].lo;
        for (unsigned int k = 0; k + 4 <= len; k += 4) {
            unsigned int a = s.set[r].lo + k, x, y;
            const char* at = PackedAt(slot, a);
            if (!at) {
                k = r == 0 ? (k | (kPage - 1)) - 3 : k;     // an arena page the point does not hold: read-only
                continue;
            }
            memcpy(&x, (const void*)(unsigned long)a, 4);
            memcpy(&y, at, 4);
            if (x == y || InKept(a))
                continue;
            if (s.asyncBad++ < 40)
                HostLog("rollback", "async check: frame %u, %#x: worker copy %#x, at the entry %#x", f, a, y, x);
        }
    }
}

/**
 * Finishes point @p f from the worker's copy: puts in what the main loop wrote after main's wait (cSSXApp::preUpdate's
 * pads, cAppMan's tick and timer fields, the execution manager's waiting flag). With SSX3_ROLLBACK_ASYNC_CHECK the
 * image is compared with the set: a word that differs outside the kept ranges is reported (the copy would restore it
 * wrong).
 */
void AsyncFinish(unsigned int f)
{
    if (s.packed) {                         // round N3D: the pages first written since the worker started, after its
        unsigned int slot = f % s.ring, n = PlatSetConversions();   // (the worker is done: the buffer may move)
        char* pages = PackedRoom(slot, n) + s.otherBytes;
        PlatSetCopyPages(pages, s.set[0].lo, s.convLog, s.convStart, n);
        s.pts[slot] = n;
    }
    char* img = s.copies[f % s.ring];
    for (unsigned int i = s.convStart, n = s.split && !s.packed ? PlatSetConversions() : 0; i < n; i++) {
        unsigned int p = s.convLog[i];      // first written after the worker started: maybe after it passed the page
        memcpy(img + (unsigned long)p * kPage, (const void*)(unsigned long)(s.set[0].lo + p * kPage), kPage);
        s.has[f % s.ring][p / 32] |= 1u << (p % 32);
    }
    for (int i = 0; i < 2; i++)
        PatchCopy(f, SSXApp->InputPads[i], kPadBytes);
    PatchCopy(f, cAppMan_TheAppMan, sizeof *cAppMan_TheAppMan);
    const cPS2ExecutionMan* em = static_cast<const cPS2ExecutionMan*>(cAppMan_TheAppMan->ExecutionMan);
    PatchCopy(f, &em->mIsWaiting, sizeof em->mIsWaiting);      // 1 while main waited (the worker copied then)
    s.asyncUsed++;
    if (!s.asyncCheck)
        return;
    if (s.packed) {
        AsyncCheckPacked(f);
        return;
    }
    const char* ref = img;
    for (int r = 0; r < s.nset; r++) {
        unsigned int len = s.set[r].hi - s.set[r].lo;
        const char* live = (const char*)(unsigned long)s.set[r].lo;
        for (unsigned int k = 0; k + 4 <= len; k += 4) {
            if (r == 0 && s.split && !(k & 4095) && !(s.has[f % s.ring][k / 4096 / 32] >> (k / 4096 % 32) & 1)) {
                k += 4092;                  // a page the race has not written (read-only): not in the copy
                continue;
            }
            if (!(k & 4095) && k + 4096 <= len && !memcmp(live + k, ref + k, 4096)) {
                k += 4092;
                continue;
            }
            unsigned int a, b;
            memcpy(&a, live + k, 4);
            memcpy(&b, ref + k, 4);
            if (a == b || InKept(s.set[r].lo + k))
                continue;
            if (s.asyncBad++ < 40)
                HostLog("rollback", "async check: frame %u, %#x: worker copy %#x, at the entry %#x", f,
                        s.set[r].lo + k, b, a);
        }
        ref += len;
    }
}

void Deactivate()
{
    if (s.request >= 0) {
        // round HD: a correction asked for in the frame the ring ends is not carried to the next ring (a heat's or a
        // race's: its AI ticks are another timeline, and its first frame would read it as a rollback past the ring)
        if (s.requestDropped++ < 8)
            HostLog("rollback", "online: the ring ends with a rollback to AI tick %d still asked for: dropped (the "
                    "state hashes check what it would have changed)", s.request);
        s.request = -1;
    }
    if (s.split && s.depth > 0)
        StaticCheck(s.arenaPages);          // the sync test: every static page once more at the race's end
    PlatSetProtectEnd();
    HostSetMainWaitHook(0, 0);
    PcSndSeamUpdateEnd();
    s.active = 0;
    s.ai = 0;
    s.diffCur = 0;
    PlatPresNotesClear();                   // the race's world goes
}

/** Starts the ring at point @p f of the race @p game runs: the set, the shadow (or the first copy). */
void Activate(cGame* game, unsigned int f)
{
    const unsigned long long ta = Now();    // round SP: the ring's start, timed (a section commit's frame)
    s.request = -1;                         // round HD: a new ring starts with no rollback asked for
    SnapDrop(0, "a new ring: lean points of another split");    // round N4
    // round FR: a free ride's ring restarted after a section commit keeps its first point as a snapshot (FenceSnap)
    s.fenceSnap = s.fenced && s.onlineDepth && game->AI ? game->AI->AITick - 1 : -1;
    s.fenced = 0;
    BuildRanges(game);
    s.ring = kRing;
    s.packed = 0;
    if (s.snap == kSnapCopy) {
        // the frames a K-tick window spans (paused frames add to it)
        s.ring = (s.depth > s.onlineDepth ? s.depth : s.onlineDepth) + 10
                 + (s.testPause > 0 ? s.depth / s.testPause + 2 : 0);
        for (unsigned int i = 0; i < kRing; i++) {
            free(s.copies[i]);
            s.copies[i] = 0;
            s.capPages[i] = s.pts[i] = 0;
        }
        s.ringBytes = s.ringPeak = 0;
    } else {
        free(s.shadow);
        free(s.dirty);
        free(s.seen);
        s.shadow = (char*)malloc(s.setPages * kPage);
        s.dirty = (unsigned int*)malloc(s.setPages * 2 * sizeof *s.dirty);
        s.seen = (unsigned char*)malloc((s.setPages + 7) / 8);
        if (!s.shadow || !s.dirty || !s.seen)
            HostFatal("rollback", "out of host memory (shadow, %u pages)", s.setPages);
        for (int r = 0; r < s.nset; r++)
            memcpy(s.shadow + (unsigned long)s.pageBase[r] * kPage, (const void*)(unsigned long)s.tracked[r][0],
                   s.tracked[r][1] - s.tracked[r][0]);
        if (s.snap == kSnapJournal)
            WrittenPages();                 // tracking starts at this point
    }
    if (s.split) {
        s.arenaPages = (s.set[0].hi - s.set[0].lo) / kPage;
        s.hasWords = (s.arenaPages + 31) / 32;
        free(s.dyn);
        free(s.image);
        free(s.convLog);
        free(s.pageHash);
        s.dyn = (unsigned int*)calloc(s.hasWords, 4);
        s.image = (char*)malloc((unsigned long)s.arenaPages * kPage);
        s.convLog = (unsigned int*)malloc(s.arenaPages * 4);
        s.pageHash = (unsigned int*)malloc(s.arenaPages * 4);
        for (unsigned int i = 0; i < s.ring; i++) {
            free(s.has[i]);
            s.has[i] = (unsigned int*)calloc(s.hasWords, 4);
        }
        if (!s.dyn || !s.image || !s.convLog || !s.pageHash || !s.has[s.ring - 1])
            HostFatal("rollback", "out of host memory (the static part's split)");
        memset(s.has[f % s.ring], 0xFF, s.hasWords * 4);   // the race's first point: a whole copy
        unsigned long long th = Now();
        PlatPageHashes(s.set[0].lo, s.arenaPages, s.pageHash);     // round ST: four threads (fork issue #40)
        th = Now() - th;
        if (PlatSetProtectBegin(s.set[0].lo, s.set[0].hi, s.dyn, s.image, s.convLog)) {
            HostLog("rollback", "the arena cannot be write-protected: points copy the whole set");
            s.split = 0;
        } else {
            HostLog("rollback", "the static part: %u arena pages read-only until written (hashes %.2f ms)",
                    s.arenaPages, th / 1e6);
        }
    }
    if (s.snap == kSnapCopy) {
        // round N3D: lean points with the split (the arena's written pages only: none yet at this first point, whose
        // arena is the pages' contents before their first writes), else K + 10 full copies (a 32-bit host's room)
        s.packed = s.split && s.packedWanted;
        s.otherBytes = s.setBytes - (s.set[0].hi - s.set[0].lo);
        if (s.packed) {
            free(s.ordOf);
            s.ordOf = (unsigned int*)malloc(s.arenaPages * 4);
            if (!s.ordOf)
                HostFatal("rollback", "out of host memory (the lean points' page order)");
            memset(s.ordOf, 0xFF, s.arenaPages * 4);
            s.ordKnown = 0;
            for (unsigned int i = 0; i < s.ring; i++)
                PackedRoom(i, 192);
            PackedCopy(f);
        } else {
            for (unsigned int i = 0; i < s.ring; i++) {
                s.copies[i] = (char*)malloc(s.setBytes);
                if (!s.copies[i])
                    HostFatal("rollback", "out of host memory (%u full copies of %u bytes)", s.ring, s.setBytes);
            }
            s.ringBytes = s.ringPeak = (unsigned long long)s.ring * s.setBytes;
            CopySet(s.copies[f % s.ring]);
        }
    }
    if (s.diffDir) {
        free(s.diffRef);
        free(s.diffCount);
        s.diffRef = (char*)malloc(s.setBytes);
        s.diffCount = (unsigned short*)calloc(s.setBytes / 4 + s.nset, sizeof *s.diffCount);
        if (!s.diffRef || !s.diffCount)
            HostFatal("rollback", "out of host memory (SSX3_SYNCTEST_DIFF)");
        unsigned int words = s.setBytes / 4 + s.nset;
        free(s.diffRender);
        free(s.diffResim);
        free(s.diffFirst);
        free(s.diffDepth);
        free(s.diffVal);
        s.diffRender = (unsigned short*)calloc(words, 2);
        s.diffResim = (unsigned short*)calloc(words, 2);
        s.diffFirst = (unsigned int*)calloc(words, 4);
        s.diffDepth = (unsigned char*)calloc(words, 1);
        s.diffVal = (unsigned int*)calloc(words, 8);
        for (unsigned int i = 0; i < s.ring; i++) {
            free(s.diffEnd[i]);
            s.diffEnd[i] = (char*)malloc(s.setBytes);
            s.diffEndOf[i] = 0;
        }
        free(s.diffKept);
        s.diffKept = (unsigned char*)calloc(words, 1);
        for (int k = 0; k < s.nkeepA + s.nkeepB && s.diffKept; k++) {
            const sRange& kr = k < s.nkeepA ? s.keepA[k] : s.keepB[k - s.nkeepA];
            if (kr.lo == (unsigned int)(unsigned long)BXrandom)
                continue;                   // (each re-simulated frame starts from its first run's: its draws compare)
            unsigned int w = 0;
            for (int i = 0; i < s.nset; i++) {
                unsigned int n = (s.set[i].hi - s.set[i].lo) / 4;
                for (unsigned int q = 0; q < n; q++)
                    if (s.set[i].lo + q * 4 + 4 > kr.lo && s.set[i].lo + q * 4 < kr.hi)
                        s.diffKept[w + q] = 1;
                w += n;
            }
        }
        if (!s.diffKept || !s.diffRender || !s.diffResim || !s.diffFirst || !s.diffDepth || !s.diffVal
            || !s.diffEnd[s.ring - 1])
            HostFatal("rollback", "out of host memory (SSX3_SYNCTEST_DIFF, per frame)");
        if (!s.diffLog) {
            char path[512];
            snprintf(path, sizeof path, "%s/frames.txt", s.diffDir);
            s.diffLog = fopen(path, "w");
        }
    }
    s.active = 1;
    s.ai = game->AI;
    s.base = f;
    for (int i = 0; i < s.nset && s.async; i++) {
        s.asyncRange[i][0] = s.set[i].lo;
        s.asyncRange[i][1] = s.set[i].hi;
    }
    if ((s.async && s.snap == kSnapCopy) || s.resimRender) {
        const cPS2ExecutionMan* em = static_cast<const cPS2ExecutionMan*>(cAppMan_TheAppMan->ExecutionMan);
        HostSetMainWaitHook(MainWaits, em ? em->mSyncSema : 0);
    }
    HostLog("rollback", "race frames from frame %u (AI tick %d, state %d); the ring's start took %.2f ms", f,
            game->AI->AITick, game->AI->CurrentAIState, (Now() - ta) / 1e6);
    if (s.onlineDepth)                      // round N0A4: what a correction can reach (PcRollbackRingTicks)
        HostLog("rollback", "online: the ring holds %u points: rollbacks reach %u frames back (the session's depth "
                "%d)", s.ring, s.ring - 2, s.onlineDepth);
    if (s.snap == kSnapCopy)                // round N3D
        HostLog("rollback", "points: %s, %u of them, %.1f MB in all now (%u KB a point and %s; full copies: %.1f "
                "MB); the first at %p", s.packed ? "lean" : "full copies", s.ring, s.ringBytes / 1048576.0,
                (s.packed ? s.otherBytes : s.setBytes) / 1024, s.packed ? "the arena's written pages" : "nothing more",
                (double)s.ring * s.setBytes / 1048576.0, (void*)s.copies[0]);
}

/**
 * True for a frame the rollback takes part in: a race with riders, its AI state from s.from on, and the replay
 * recording or starting the race (tReplayState kGameRecording, kPreRace .. kStartRace1): the post-race replay (the
 * playback states, kReplayEnd .. kReplayInit) plays the recorded race again with the same cAI from AI tick 1; it is
 * presentation, and its AI ticks run backwards against the ring's. The game flow must be in the race: the gate or
 * riding (kGFSM_Gate, kGFSM_Riding); PostEvent's results and replay, End and the next heat's reload are not (a restore
 * there would put back a race the game is tearing down). Round PQ (docs/online/ROLLBACK.md section 17): nor is the
 * finish line. The frame that enters it (its entry still riding, the results gate's release) is the ring's last; the
 * next frame's entry ends the ring before any restore. That was so before PQ only because cGFFinishlineState::
 * gainFocus ends the replay's recording (kReplayEnd, set by cReplay::update in the same frame); the finish line's
 * update, which queues the podium and starts its script file's load (pc/net/podium.cpp), runs from that next frame
 * on, and must never be re-simulated: the file layer stays live across a restore (section 3).
 */
bool Eligible(cGame* game)
{
    const cAI* ai = game ? game->AI : 0;
    int replay = game && game->Replay ? game->Replay->State : kGameRecording;
    // round OF1: a multi-rider free ride rides in AIS_Freeride from its first tick (no countdown); round EV: the
    // backcountry Jam has no countdown either (game mode 6: AIS_PreRace, then AIS_Race): its pre-race ticks count
    const bool state = ai && (ai->CurrentAIState >= s.from
                              || (ai->CurrentAIState == AIS_Freeride && PcNetFreeRideOn())
                              || (ai->CurrentAIState == AIS_PreRace && PcNetFormatNoCountdown()));
    return ai && ai->NumberOfRidersAllocated > 0 && ai->Riders[0] && state
           && SSXApp && SSXApp->InputPads[0] && SSXApp->InputPads[1] && game->World
           && (replay == kGameRecording || (replay >= kPreRace && replay <= kStartRace1))
           && game->mCurrentStateID >= kGFSM_Gate && game->mCurrentStateID < kGFSM_Finishline;
}

/** The cameras' stream readiness (cCamera::bStreamIsReady, cGameViewMan::updateStreamFocus) into @p ready. */
void ReadReady(const cGame* game, int* ready)
{
    const cGameViewMan* vm = game->ViewMan;
    for (int i = 0; i < 2; i++)
        ready[i] = vm && vm->PlayerCamera[i] ? vm->PlayerCamera[i]->bStreamIsReady : 0;
}

void Record(cGame* game, unsigned int f)
{
    sFrameRec& r = Rec(f);
    const cAI* ai = game->AI;
    r.valid = 1;
    r.stale = 0;                            // (its point was just taken)
    r.pausedEnd = -1;
    r.ai = ai;
    r.aiTick = ai->AITick;
    r.raceTick = ai->EventTimerTick;
    r.aiState = ai->CurrentAIState;
    r.appTick = cAppMan_TheAppMan->Tick;
    r.timerTick = cAppMan_TheAppMan->TimerTick;
    r.frameCount = GrMan->getCurrentFrameCount();
    r.renders = cNullGraphicsMan::renderCount() - s.renderBias;
    r.fracTick = cAppMan_TheAppMan->FracTick;
    ReadReady(game, r.ready);
    r.can = cGarbageMan_mCurCan;
    memcpy(r.bx, BXrandom, sizeof r.bx);
    for (int i = 0; i < 2; i++)
        memcpy(r.pads[i], SSXApp->InputPads[i], kPadBytes);
    r.sims = 0;
    r.hash = 0;
    r.litN = r.litViews = r.litFull = 0;
    r.finishTick = s.finishTick;
    r.state = game->mCurrentStateID;
}

/** Logs a sync test failure: the frame, its ticks and what differs. */
void Fail(unsigned int g, const char* fmt, int a, int b)
{
    s.failures++;
    if (s.reports++ < kMaxReports) {
        const sFrameRec& r = Rec(s.resimFrame);
        char what[160];
        snprintf(what, sizeof what, fmt, a, b);
        HostLog("rollback", "SYNC TEST FAILED: frame %u (AI tick %d, race tick %d), rollback to frame %u: %s",
                s.resimFrame, r.aiTick, r.raceTick, g, what);
    }
    if (s.fatal)
        HostFatal("rollback", "SSX3_SYNCTEST_FATAL: the sync test failed");
}

bool Rollback(cGame* game, unsigned int g, unsigned int f);

/** The online rollback asked for (PcRollbackRequest) at the entry of frame @p f: to the frame of that AI tick. */
/** The oldest frame a rollback at the entry of frame @p f can go back to (the ring's points, less a margin of 2). */
unsigned int OldestFrame(unsigned int f)
{
    unsigned int o = f - s.base < s.ring - 2 ? s.base : f - (s.ring - 2);
    while (o < f && Rec(o).stale)
        o++;                                // (round N0A5: a stale point is no start, TargetPoint)
    return o;
}

/**
 * The point a rollback to frame @p g starts from: g, or the newest frame before it whose point is not stale (one
 * frame back with SSX3_ROLLBACK_RESIM_POINTS=2: no re-simulation skips two points in a row), when that is still in the
 * ring for a rollback from @p f (as far back as OldestFrame). @return the frame, or ~0u when there is none.
 */
unsigned int TargetPoint(unsigned int g, unsigned int f)
{
    const unsigned int target = g;
    while (Rec(g).stale) {
        if (g == s.base || f - (g - 1) > s.ring - 2 || !Rec(g - 1).valid || Rec(g - 1).ai != s.ai)
            return ~0u;
        g--;
    }
    if (g != target) {
        s.staleStarts++;
        s.staleTargets += target - g;
    }
    return g;
}

/** Logs an online request the ring cannot serve (round N0A4: with the ring's reach, against the session's depth). */
void TooDeep(int tick, unsigned int f)
{
    s.onlineTooDeep++;
    if (s.onlineTooDeep <= 10)
        HostLog("rollback", "online: AI tick %d not in the ring (the newest frame's tick %d, the oldest reachable %d: "
                "%u points, %u frames back; the session's depth %d): not rolled back", tick, Rec(f - 1).aiTick,
                Rec(OldestFrame(f)).aiTick, s.ring, f - OldestFrame(f), s.onlineDepth);
}

/**
 * Round HD: the ring restarts within the race (a wider set, a free ride's fence) while a correction is asked for: it is
 * lost, and counted as one the ring could not reach (the session's backstop resynchronises), as before HD when the new
 * ring's first frame read it.
 */
void LoseRequest(const char* why)
{
    if (s.request < 0)
        return;
    s.onlineTooDeep++;
    if (s.onlineTooDeep <= 10)
        HostLog("rollback", "online: AI tick %d not rolled back: %s", s.request, why);
    s.request = -1;
}

void OnlineRollback(cGame* game, unsigned int f)
{
    int tick = s.request;
    unsigned int g = f;
    s.request = -1;
    while (g > s.base && f - g < s.ring - 2) {
        const sFrameRec& r = Rec(g - 1);
        if (!r.valid || r.ai != s.ai || r.aiTick < tick)
            break;
        g--;
    }
    // g: the oldest frame at or after the tick (a frame whose tick is the target, or a paused frame just before it)
    s.target = g;
    if (g == f || Rec(g).aiTick != tick || (g = TargetPoint(g, f)) == ~0u) {
        TooDeep(tick, f);
        return;
    }
    s.inOnline = 1;
    PcSmoothRollback(game, 0);              // pc/net/smooth.cpp: the riders as drawn before the rollback ...
    if (!Rollback(game, g, f))
        s.request = tick;                   // the sound thread was busy: at the next frame
    else
        PcSmoothRollback(game, 1);          // ... and corrected: their visual offsets
    s.inOnline = 0;
}

/**
 * BXrandom at the start of re-simulated frame @p j. In the set (the default since round N0A5) it is what the restore
 * and the frames before it left: a faithful re-simulation (its render included) starts each frame from its first run's
 * value, which is checked (bxDiverged; not in a wrong re-simulation), and a correction (online, or the sync test's
 * predicted frame) gives the frame's record its corrected value. SSX3_SYNCTEST_BX=live sets each frame's first-run
 * value (parts 1-4), =scramble a scrambled one (the test that the simulation never reads BXrand).
 */
void BxFrameStart(unsigned int j)
{
    sFrameRec& r = Rec(j);
    if (s.bxMode != kBxSet) {
        memcpy(BXrandom, r.bx, sizeof r.bx);
        if (s.bxMode == kBxScramble)
            for (int i = 0; i < 6; i++)
                BXrandom[i] ^= 0x9E3779B9u * (j + 1 + i);
        return;
    }
    if (s.inWrong)
        return;
    if (s.inOnline || (j == s.wrongF && s.wrongF)) {
        memcpy(r.bx, BXrandom, sizeof r.bx);
        return;
    }
    if (memcmp(r.bx, BXrandom, sizeof r.bx) && s.bxDiverged++ < kMaxReports)
        HostLog("rollback", "BXrandom diverged: re-simulated frame %u starts from %08x %08x, its first run from "
                "%08x %08x", j, BXrandom[0], BXrandom[1], r.bx[0], r.bx[1]);
}

/**
 * BXrandom at the end of a rollback to frame @p f (in the set): frame f's first run goes on from the re-simulated
 * value, which its record takes (after a wrong re-simulation, a correction or an online rollback); a faithful
 * re-simulation must end on the recorded value (checked as BxFrameStart does).
 */
void BxRollbackEnd(unsigned int f)
{
    if (s.bxMode != kBxSet)
        return;
    sFrameRec& r = Rec(f);
    if (!s.inWrong && !s.inOnline && !s.wrongF && memcmp(r.bx, BXrandom, sizeof r.bx)
        && s.bxDiverged++ < kMaxReports)
        HostLog("rollback", "BXrandom diverged: the re-simulation to frame %u ends on %08x %08x, its first run's "
                "entry %08x %08x", f, BXrandom[0], BXrandom[1], r.bx[0], r.bx[1]);
    memcpy(r.bx, BXrandom, sizeof r.bx);
}

/**
 * Round RX: race tick - AI tick now, for SnapPointDue (-1: not known, or no snapshots: none of their points taken).
 * Called at a rollback's start (a frame's entry), outside the re-simulation.
 */
int SnapRaceOffset()
{
    if (!s.onlineDepth || s.snapMax <= 0 || !s.packed)
        return -1;
    const int raceTick = PcRaceTick(), aiTick = PcRaceAiTick(raceTick);
    return raceTick >= 0 && aiTick >= 0 ? raceTick - aiTick : -1;
}

/**
 * Round RX: 1 when frame @p j's point may be the next snapshot's (PcRollbackSnapKeepWhy): it holds the state after a
 * hash check's tick (race tick T, a multiple of kNetHashEvery: the server's hash vouches for it) and the newest
 * snapshot is old enough for another. @p raceOff: SnapRaceOffset's (a tick across the race's reset has another: no).
 */
bool SnapPointDue(unsigned int j, int raceOff)
{
    if (raceOff < 0)
        return false;
    const int aiTick = Rec(j).aiTick - 1, raceTick = aiTick + raceOff;
    if (raceTick <= 0 || raceTick % kNetHashEvery != 0 || PcRaceAiTick(raceTick) != aiTick)
        return false;
    const sSnap* newest = SnapNewest();
    return !newest || raceTick >= newest->raceTick + s.snapEvery;
}

/**
 * Round RX: whether a re-simulation from frame @p g to @p f takes frame @p j's point (@p last: the newest frame it
 * took one of, or g). A later rollback goes back to the first tick whose confirmed input differs: after the confirmed
 * frontier, which is at or after this rollback's target (its tick's input was confirmed now). So the points of the
 * resimAhead frames after the target, the likeliest next targets (confirmations move on by a tick or two a frame);
 * then one in resimRun frames at least, so a next target in between goes back resimRun - 1 frames at most (and the
 * ring's stale runs, which the session's reach counts out at its old end, stay as short); and a snapshot's hash tick
 * when one is due. The frames from g to the target (TargetPoint went back over stale points) are before the frontier:
 * never a target again. SSX3_ROLLBACK_RESIM_POINTS=N: round N0A5's rule (the start's next two, every Nth, the last).
 */
bool ResimPoint(unsigned int j, unsigned int g, unsigned int f, unsigned int last, int raceOff)
{
    if (s.resimPoints > 0)
        return j == f || j - g <= 2 || (j - g) % (unsigned int)s.resimPoints == 0;
    if (j > s.target && j - s.target <= (unsigned int)s.resimAhead)
        return true;
    if (j - last >= (unsigned int)s.resimRun)
        return true;
    if (SnapPointDue(j, raceOff)) {
        s.snapPoints++;
        return true;
    }
    return false;
}

/**
 * Rolls back from point @p f to point @p g and re-simulates frames g .. f - 1 with their recorded inputs.
 * @return false when the sound thread is busy (nothing done: the caller tries at a later frame)
 */
bool Rollback(cGame* game, unsigned int g, unsigned int f)
{
    if (!PlatAudioHold(1)) {
        s.deferred++;
        return false;
    }
    unsigned long long t0 = Now(), tk;
    cAppMan* app = cAppMan_TheAppMan;
    s.diffGroup = g;
    unsigned int off = Keep(s.keepA, s.nkeepA, 0, 1);
    Keep(s.keepB, s.nkeepB, off, 1);
    KeepNotes(1);
    if (s.diffDir)
        CopySet(s.diffRef);
    int liveTimer = app->TimerTick, liveFrames = GrMan->getCurrentFrameCount();
    float liveFrac = app->FracTick;
    tk = Now();
    s.cost.keepNs += tk - t0;
    RestorePoint(g, f);
    unsigned long long tr0 = Now();
    Keep(s.keepA, s.nkeepA, 0, 0);
    s.cost.keepNs += Now() - tr0;
    s.cost.restoreNs -= Now() - tr0 + (tk - t0);    // (restoreNs below: the restore proper)
    s.finishTick = Rec(g).finishTick;
    unsigned char wrongPads[2][kPadBytes];
    if (s.inWrong)                          // the prediction: each pad held at its value before the window
        memcpy(wrongPads, Rec(g != s.base ? g - 1 : g).pads, sizeof wrongPads);
    unsigned long long t1 = Now();
    unsigned int last = g;                  // the newest frame with a point (the start's, restored)
    const int raceOff = SnapRaceOffset();
    s.inResim = 1;
    for (unsigned int j = g; j < f; j++) {
        const sFrameRec& r = Rec(j);
        const sFrameRec& next = Rec(j + 1);
        s.resimFrame = j;
        s.resimSims = 0;
        app->TimerTick = r.timerTick;
        app->FracTick = r.fracTick;
        Gfx()->setFrameCount(r.frameCount);
        BxFrameStart(j);
        unsigned int bx0[6];
        memcpy(bx0, BXrandom, sizeof bx0);
        if (s.inWrong)
            for (int i = 0; i < 2; i++)
                memcpy(SSXApp->InputPads[i], wrongPads[i], kPadBytes);
        unsigned long long tu = Now();
        PcSndSeamResimBegin(j);
        unsigned long long tu1 = Now();
        game->update();
        s.cost.seamNs += tu1 - tu;
        s.cost.updateNs += Now() - tu1;
        if (s.resimRender && next.renders != r.renders) {   // its first run rendered after the update: so does
            unsigned long long tr = Now();                  // this one, dropping the frame (docs/online/ROLLBACK.md
            const int discarding = cNullGraphicsMan::discarding();  // (round N3E: the session's freeze stays)
            cNullGraphicsMan::setDiscard(1);                // §9; its sound calls replay as the update's)
            GfxSetLean(s.lean);
            s.inRender = 1;
            s.resimViews = 0;
            game->render();
            s.inRender = 0;
            GfxSetLean(0);
            cNullGraphicsMan::setDiscard(discarding);
            s.renderBias++;
            s.cost.renderNs += Now() - tr;
            s.cost.renders++;
        }
        tu = Now();
        PcSndSeamResimEnd();
        s.cost.seamNs += Now() - tu;
        liveTimer += app->TimerTick - r.timerTick;          // vblanks delivered during the update
        if (s.resimSims != r.sims && !s.inWrong)
            Fail(g, "the frame simulated %d ticks; its first run %d", s.resimSims, r.sims);
        if (memcmp(bx0, BXrandom, sizeof bx0))
            s.bxDraws++;                                    // frames whose update or render drew BXrand
        if (next.can != cGarbageMan_mCurCan)
            cGarbageMan::Update();                          // the frame's render rotated the cans
        for (int i = 0; i < 2; i++)
            memcpy(SSXApp->InputPads[i], next.pads[i], kPadBytes);
        app->Tick = next.appTick;
        tu = Now();
        if (ResimPoint(j + 1, g, f, last, raceOff)) {
            ClosePoint(j + 1);
            Rec(j + 1).stale = 0;
            last = j + 1;
            s.resimTaken++;
        } else {
            Rec(j + 1).stale = 1;
            s.resimSkipped++;
        }
        s.cost.resimPointNs += Now() - tu;
        Rec(j + 1).finishTick = s.finishTick;   // the point's state as re-simulated
        s.cost.resimFrames++;
        s.cost.resimTicks += r.sims;
    }
    s.inResim = 0;
    app->TimerTick = liveTimer;
    app->FracTick = liveFrac;
    Gfx()->setFrameCount(liveFrames);
    BxRollbackEnd(f);
    unsigned long long tb = Now();
    Keep(s.keepB, s.nkeepB, off, 0);
    KeepNotes(0);
    s.cost.keepNs += Now() - tb;
    PlatAudioHold(0);
    if (s.diffDir && !s.inWrong && !s.inOnline && !s.wrongF)
        DiffCount(s.diffRef);               // (a faithful rollback's: a wrong one or a correction changes the set)
    if (s.inOnline) {
        s.onlineRollbacks++;
        s.onlineFrames += f - g;
    }
    if (game->AI->AITick != Rec(f).aiTick && !s.inWrong) {
        s.resimFrame = f;
        Fail(g, "the re-simulation ended on AI tick %d, not %d", game->AI->AITick, Rec(f).aiTick);
    }
    unsigned long long t2 = Now();
    s.cost.rollbacks++;
    s.cost.restoreNs += t1 - t0;
    s.cost.restoreMax = t1 - t0 > s.cost.restoreMax ? t1 - t0 : s.cost.restoreMax;
    s.cost.resimNs += t2 - t1;
    s.cost.resimMax = t2 - t1 > s.cost.resimMax ? t2 - t1 : s.cost.resimMax;
    return true;
}

/** The sync test at the entry of frame @p f: rolls back s.depth ticks when the ring holds them. */
void SyncTest(cGame* game, unsigned int f)
{
    int need = s.depth;
    unsigned int g = f;
    while (need > 0) {
        if (g == s.base || f - g >= s.ring - 2)
            return;                         // not enough history yet
        g--;
        const sFrameRec& r = Rec(g);
        if (!r.valid || r.ai != s.ai)
            return;
        need -= r.sims;
    }
    s.target = g;
    if ((g = TargetPoint(g, f)) == ~0u)
        return;                             // (its point stale, and the frame before it out of the ring)
    if (PcCtmRollbackCrossesAnswer(Rec(g).raceTick)) {
        s.careerSkipped++;                  // round K2: a career prompt's answer between: never re-simulated across
        return;                             // (online a client applies it at a confirmed tick: no rollback crosses it)
    }
    if (s.wrong > 0 && s.wrongPending) {    // the correction: back to the wrong rollback's point, the recorded input
        if (Rec(s.wrongG).valid && Rec(s.wrongG).ai == s.ai && f - s.wrongG < s.ring - 2 && s.wrongG >= s.base)
            g = s.wrongG;
        else
            s.wrongSkipped++;
        if (Rollback(game, g, f)) {
            s.wrongPending = 0;
            s.wrongF = 0;
        }
        return;
    }
    if (s.wrong > 0 && ++s.wrongCount % (unsigned int)s.wrong == 0) {
        s.inWrong = 1;
        if (Rollback(game, g, f)) {
            s.wrongRollbacks++;
            s.wrongPending = 1;
            s.wrongG = g;
            s.wrongF = f;
        }
        s.inWrong = 0;
        return;
    }
    Rollback(game, g, f);
}

/**
 * The results gate's delay (round N3A): a pending kGFSM_Finishline is released in the update entered at AI tick
 * finishTick + kGateDelay, in a first run and in every re-simulation alike. The prediction cap (session.h: 15 fixed,
 * or adaptive up to 30) makes the finish tick confirmed before then: at finishTick + 32 the confirmed tick is at least
 * finishTick + 2 (+ 17 at 15; the sync test's stand-in, K behind: + 32 - K). The rule before it (release once
 * confirmed >= finishTick) released at a tick that depended on when inputs arrived: a re-simulation with a newer
 * confirmed tick released earlier than its first run (ROLLBACK.md section 13).
 */
enum { kGateDelay = 32 };

/**
 * The results gate at a frame's entry (first run or re-simulation): holds a pending kGFSM_Finishline back for this
 * update until the AI tick reaches finishTick + kGateDelay; simulation state only (the AI tick and the finish tick,
 * which the frame records keep). PcHook_update_end puts it back. Should the finish tick still be unconfirmed then
 * (it cannot be under the prediction cap), the state is held on and the frame counted (gateLate).
 */
void GateBegin(cGame* game)
{
    s.held = 0;
    if (!s.gate || !(s.active || s.gateOnly) || game->mPendingStateID != kGFSM_Finishline)
        return;
    if (s.finishTick < 0)
        s.finishTick = game->AI->AITick;    // (asked for before the ring started: the newest tick stands in)
    if (game->AI->AITick - s.finishTick >= kGateDelay) {
        if (s.finishTick <= s.confirmed) {
            if (s.inResim)
                s.releasesResim++;
            else
                s.releases++;
            if (s.gateOnly)
                HostLog("rollback", "results gate (no ring): released at AI tick %d (race tick %d; finish asked at AI "
                        "tick %d, %u frames held)", game->AI->AITick, game->AI->EventTimerTick, s.finishTick, s.holds);
            return;
        }
        if (!s.inResim && s.gateLate++ < 4)
            HostLog("rollback", "results gate: the finish tick %d is not confirmed at AI tick %d (confirmed %d): "
                    "held on", s.finishTick, game->AI->AITick, s.confirmed);
    }
    s.held = game->mPendingStateID;
    game->mPendingStateID = 0;
    s.holds += !s.inResim;
}

/** The results gate at a frame's end: the held state is pending again; the transitions' log. */
void GateEnd(cGame* game)
{
    if (s.held && game->mPendingStateID == 0)
        game->mPendingStateID = s.held;
    s.held = 0;
    if (s.gateOnly && !s.active) {
        int st = game->mCurrentStateID;
        if (s.gateAiTick >= 0 && st != s.lastState && s.lastState >= 0 && s.transitions++ < 64)
            HostLog("rollback", "game state %d -> %d (no ring; AI tick %d, race tick %d, AI state %d; finish asked at "
                    "AI tick %d)", s.lastState, st, game->AI->AITick, game->AI->EventTimerTick,
                    game->AI->CurrentAIState, s.finishTick);
        s.lastState = s.gateAiTick >= 0 ? st : -1;
        return;
    }
    if (!s.active)
        return;
    int st = game->mCurrentStateID;
    // a first-run frame: a change from the previous frame; a re-simulated one: a change its first run did not make
    int was = s.inResim ? Rec(s.resimFrame).state : s.lastState;
    int firstRun = s.inResim ? Rec(s.resimFrame + 1).state : st;
    if (st != was && (!s.inResim || st != firstRun) && s.transitions++ < 64)
        HostLog("rollback", "game state %d -> %d in frame %u%s (AI tick %d, race tick %d, AI state %d; finish asked "
                "at AI tick %d, confirmed %d)", was, st, s.inResim ? s.resimFrame : s.cur,
                !s.inResim ? "" : s.inWrong ? " (a wrong re-simulation)" : " (re-simulated; not in its first run)",
                game->AI->AITick, game->AI->EventTimerTick, game->AI->CurrentAIState, s.finishTick, s.confirmed);
    if (!s.inResim)
        s.lastState = st;
}

/**
 * The results gate's frame entry without a ring (PcRollbackGateOnly, round N3C): the finish tick goes with the race
 * (forgotten outside one, or when the AI tick goes back: a reload), and every simulated tick is confirmed (a server's
 * inputs are final; a spectator simulates only the server's frames).
 */
void GateOnlyBegin(cGame* game)
{
    s.held = 0;
    if (!Eligible(game) || (s.gateAiTick >= 0 && game->AI->AITick < s.gateAiTick)) {
        s.finishTick = -1;
        s.gateAiTick = -1;
        if (!Eligible(game))
            return;
    }
    s.gateAiTick = game->AI->AITick;
    s.confirmed = game->AI->AITick;
    GateBegin(game);
}

void AddCost(sCost& a, const sCost& b)
{
    a.snapNs += b.snapNs;
    a.restoreNs += b.restoreNs;
    a.resimNs += b.resimNs;
    a.totalNs += b.totalNs;
    a.findNs += b.findNs;
    a.resetNs += b.resetNs;
    a.bookNs += b.bookNs;
    a.copyNs += b.copyNs;
    a.snapMax = b.snapMax > a.snapMax ? b.snapMax : a.snapMax;
    a.restoreMax = b.restoreMax > a.restoreMax ? b.restoreMax : a.restoreMax;
    a.resimMax = b.resimMax > a.resimMax ? b.resimMax : a.resimMax;
    a.totalMax = b.totalMax > a.totalMax ? b.totalMax : a.totalMax;
    a.frames += b.frames;
    a.rollbacks += b.rollbacks;
    a.resimFrames += b.resimFrames;
    a.resimTicks += b.resimTicks;
    a.renders += b.renders;
    a.renderNs += b.renderNs;
    a.keepNs += b.keepNs;
    a.updateNs += b.updateNs;
    a.hashNs += b.hashNs;
    a.seamNs += b.seamNs;
    a.resimPointNs += b.resimPointNs;
    a.splitPages += b.splitPages;
    a.checked += b.checked;
    a.checkNs += b.checkNs;
    a.pages += b.pages;
    a.pagesMax = b.pagesMax > a.pagesMax ? b.pagesMax : a.pagesMax;
}

void LogCost(const char* when, const sCost& c)
{
    double fr = c.frames ? c.frames : 1, rb = c.rollbacks ? c.rollbacks : 1;
    double points = c.frames + c.resimFrames ? c.frames + c.resimFrames : 1;
    unsigned int inUse, peak;
    int blocks;
    PlatPresPoolStats(&inUse, &peak, &blocks);
    HostLog("rollback", "%s: %u frames, %u rollbacks (%u frames, %u ticks re-simulated), %u failures", when, c.frames,
            c.rollbacks, c.resimFrames, c.resimTicks, s.failures);
    HostLog("rollback", "  per point %.3f ms (max %.3f): find %.3f, reset %.3f, bookkeeping %.3f, copies %.3f; "
            "%.0f pages (max %u)", c.snapNs / points / 1e6, c.snapMax / 1e6, c.findNs / points / 1e6,
            c.resetNs / points / 1e6, c.bookNs / points / 1e6, c.copyNs / points / 1e6, c.pages / points, c.pagesMax);
    HostLog("rollback", "  per rollback restore %.3f ms (max %.3f), re-sim %.3f ms (max %.3f; %.3f ms a tick, points "
            "included); per frame in all %.3f ms (max %.3f)", c.restoreNs / rb / 1e6, c.restoreMax / 1e6,
            c.resimNs / rb / 1e6, c.resimMax / 1e6, c.resimTicks ? c.resimNs / (double)c.resimTicks / 1e6 : 0.0,
            c.totalNs / fr / 1e6, c.totalMax / 1e6);
    HostLog("rollback", "  re-simulated frames drawing BXrand %u; starting from another BXrandom than their first "
            "runs %u (%s); pool %u KB (peak %u, %d blocks)", s.bxDraws, s.bxDiverged, s.bxMode == kBxSet ? "in the set"
            : s.bxMode == kBxLive ? "SSX3_SYNCTEST_BX=live" : "SSX3_SYNCTEST_BX=scramble", inUse / 1024, peak / 1024,
            blocks);
    if (s.resimRender)
        HostLog("rollback", "  re-simulated renders: %u (%.3f ms each, frames dropped)", c.renders,
                c.renders ? c.renderNs / (double)c.renders / 1e6 : 0.0);
    if (s.resimRender || s.hashSkipped)     // round RX (in the race)
        HostLog("rollback", "  re-simulated frames: %u views not walked (their lists: the first run's %u lit "
                "instances, %u changed since; SSX3_ROLLBACK_WALK=1 walks), %u walked (not recorded), %u ticks not "
                "hashed here (nothing reads it)", s.walksSkipped, s.litReplayed, s.litDropped, s.walksKept,
                s.hashSkipped);
    double rf = c.resimFrames ? c.resimFrames : 1;
    HostLog("rollback", "  per re-simulated frame: update %.3f ms (of it the state hash %.3f), render %.3f, point "
            "%.3f, seam %.3f; per rollback: restore %.3f, kept ranges %.3f", (c.updateNs) / rf / 1e6,
            c.hashNs / rf / 1e6, c.renderNs / rf / 1e6, c.resimPointNs / rf / 1e6, c.seamNs / rf / 1e6,
            c.restoreNs / rb / 1e6, c.keepNs / rb / 1e6);
    if (s.resimPoints > 1)
        HostLog("rollback", "  re-simulations took every %d%s point: %u not taken (in the race), %u rollbacks started "
                "a frame earlier (a stale point)", s.resimPoints, s.resimPoints == 2 ? "nd" : "th", s.resimSkipped,
                s.staleTargets);
    if (s.resimPoints == 0)                 // round RX
        HostLog("rollback", "  re-simulations took %u points (the %d frames after the target, one in %d at least, %u "
                "for a snapshot), %u not taken (in the race); %u rollbacks started before their target (a stale "
                "point: %u frames back, %.1f each)", s.resimTaken, s.resimAhead, s.resimRun, s.snapPoints,
                s.resimSkipped, s.staleStarts, s.staleTargets, s.staleStarts ? s.staleTargets / (double)s.staleStarts
                : 0.0);
    if (s.split)
        HostLog("rollback", "  static part: %u of %u arena pages written in the race (%.1f MB), %.0f a point copied "
                "(main); static check %llu pages, %u changed, %.3f ms a frame", PlatSetConversions(), s.arenaPages,
                PlatSetConversions() * 4096.0 / 1048576.0, c.splitPages / points, c.checked,
                s.staticBad, c.checkNs / fr / 1e6);
    if (s.packed)                           // round N3D
        HostLog("rollback", "  lean points: %u, %.1f MB now, %.1f MB at most (full copies: %.1f MB)", s.ring,
                s.ringBytes / 1048576.0, s.ringPeak / 1048576.0, (double)s.ring * s.setBytes / 1048576.0);
    if (s.async)
        HostLog("rollback", "  worker copies: %u points (%.3f ms each on the worker), %u copied on main instead; "
                "async check: %u words", s.asyncUsed, s.asyncUsed ? s.asyncCopyNs / (double)s.asyncUsed / 1e6 : 0.0,
                s.asyncMissed, s.asyncBad);
}

void Summary(const char* when)
{
    sCost c = s.total;
    AddCost(c, s.cost);
    LogCost(when, c);
    HostLog("rollback", "sync test %s: %u failures over %u rollbacks; %u deferred (the sound thread busy); %u "
            "paused first-run frames; sound driver ticks held %u", s.failures ? "FAILED" : "passed", s.failures,
            c.rollbacks, s.deferred, s.pausedFrames, PlatAudioHeldTicks());
    if (s.careerSkipped)
        HostLog("rollback", "sync test: %u rollbacks not done across a career prompt's answer (round K2)", s.careerSkipped);
    HostLog("rollback", "results gate: %u first-run frames held, released in %u first-run / %u re-simulated frames "
            "(%u first-run frames unconfirmed at the release tick); wrong predictions: %u rollbacks (%u ticks, %u "
            "with another hash, %u predicted frames corrected, %u corrections not reachable)", s.holds, s.releases,
            s.releasesResim, s.gateLate, s.wrongRollbacks, s.wrongTicks, s.wrongDiffer, s.wrongFixed, s.wrongSkipped);
    if (s.onlineDepth)
        HostLog("rollback", "online: %u rollbacks (%u frames re-simulated), %u requests out of the ring (%u points, "
                "%u frames back); %u dropped at a ring's end, %u to AI tick 0 from the first point", s.onlineRollbacks,
                s.onlineFrames, s.onlineTooDeep, s.ring, s.ring - 2, s.requestDropped, s.preRing);
    if (s.onlineDepth && s.reachN)          // round RX: what the session's hold read (pc/net/netgame.cpp CatchUpRing)
        HostLog("rollback", "online: the ring's reach (the session's hold) once full: %d ticks at least, %.1f on "
                "average over %u frames", s.reachMin, s.reachSum / (double)s.reachN, s.reachN);
    char seam[300];
    PcSndSeamStats(seam, sizeof seam);
    HostLog("rollback", "%s", seam);
}

} // namespace

/**
 * The hook update_begin (cGame::update's entry; include/pc_hook.h): with rollback on, the frame's record, the point
 * (journal entry or copy), with the sync test the rollback of SSX3_SYNCTEST ticks and their re-simulation, then the
 * results gate. A frame outside a race (or before s.from), or an AI tick that went back (a restart), ends the ring.
 * Off: returns at once; a re-simulated frame: the results gate only.
 * @param game the game module about to update
 */
/**
 * Round FR (fork issue #7): a free ride's ring restarted after a section commit (PcRollbackFence) keeps its first point
 * as a snapshot, as round HD keeps a heat's start (pc/net/netgame.cpp HeatSnap). The restart dropped every snapshot
 * (another split), and the next hash-confirmed one comes only with a matching hash: a desync in between (the user's
 * 0.2.3 test: at the restart's first hash) found no snapshot and left the race for the lobby. The point is the state
 * after the commit's sections settled, reached on confirmed ticks only (pc/net/freeride.cpp PcNetFreeRideLockFrom);
 * the next hash check vouches for it, and a desync again before that drops it (SnapResync). Called at each first-run
 * frame's entry until kept: the point is closed once a later frame is entered.
 */
void FenceSnap()
{
    if (!s.active || !s.onlineDepth || s.inResim || Rec(s.cur).aiTick <= s.fenceSnap + 1)
        return;                             // (the ring's first frame: its point not closed yet)
    const int ai = s.fenceSnap;
    int rt = PcRaceTick();
    for (int k = 0; k < 64 && rt > 0 && PcRaceAiTick(rt) > ai; k++)
        rt--;
    const int r = rt > 0 && PcRaceAiTick(rt) == ai
                  ? PcRollbackSnapKeepWhy(rt, ai, "a free ride's ring after a section commit: its first point") : 0;
    if (r < 0)
        return;
    HostLog("rollback", "online: the restarted ring's first point (AI tick %d, race tick %d) %s", ai + 1, rt,
            r ? "kept as a snapshot: a desync before the next check goes back to it" : "not kept as a snapshot");
    s.fenceSnap = -1;
}

extern "C" void PcHook_update_begin(struct cGame* game)
{
    PcNetFreeRideFrame(game);                   // round OF1: the free ride's watchdog (inert otherwise)
    if (s.on < 0)
        Init();
    if (!s.on) {
        if (s.gateOnly)
            GateOnlyBegin(game);
        return;
    }
    if (s.inResim) {
        GateBegin(game);
        return;
    }
    PcSndSeamUpdateEnd();                       // the previous frame's sound calls (its render's too) all recorded
    unsigned long long tw = Now();
    bool asyncReady = AsyncWait(s.frame);       // (before anything frees or rewrites the copies)
    tw = Now() - tw;
    s.diffCur = 0;
    if (!Eligible(game) || (s.active && (game->AI != s.ai || game->AI->AITick < Rec(s.cur).aiTick))) {
        if (s.active && SnapNewest())       // round N4B: why the snapshots can no longer be used
            HostLog("rollback", "online: the ring ends at frame %u (game flow %d, replay state %d, AI tick %d): no "
                    "snapshot restore from here", s.frame, game ? game->mCurrentStateID : -1,
                    game && game->Replay ? game->Replay->State : -1, game && game->AI ? game->AI->AITick : -1);
        if (s.active)
            Deactivate();
        s.finishTick = -1;
        if (!Eligible(game))
            return;
    }
    // the heap grew past the set: a new ring, a wider set. Round SP: not at a fence, which ends the ring itself (a
    // section commit's sections now load within its frame, before this check: its fence keeps the new ring's snapshot)
    if (s.active && !s.fence && PlatArenaHighWater() > s.set[0].hi) {
        HostLog("rollback", "the arena's high-water mark %#x passed the set's end %#x: the ring restarts",
                PlatArenaHighWater(), s.set[0].hi);
        LoseRequest("the ring restarts (a wider set)");
        Deactivate();
    }
    if (s.fence || PcNetFreeRideSettling()) {   // round OF1: no rollback crosses a free ride's section commit
        if (s.active) {
            if (s.fences++ < 64)
                HostLog("rollback", "fence at frame %u (AI tick %d): the ring ends; a new one once the sections have "
                        "settled", s.frame, game->AI->AITick);
            LoseRequest("a fence ends the ring");
            Deactivate();
            s.fenced = 1;
        }
        s.fence = 0;
        if (PcNetFreeRideSettling()) {
            s.fenceFrames++;
            return;                         // no point while a commit's sections stream in (outside the simulation)
        }
    }
    unsigned long long t0 = Now();
    unsigned int f = s.frame++;
    if (!s.active) {
        Activate(game, f);
    } else {
        sFrameRec& prev = s.rec[(f - 1) % kRing];  // the previous frame's stream pause decision: its update's own
        prev.paused = prev.pausedEnd >= 0 ? prev.pausedEnd : game->IsStreamPaused;
        s.pausedFrames += prev.paused != 0;
        if (CatchingUp(game->AI->AITick)) {
            s.catchUpSkipped++;             // (a worker copy that ran anyway is not used)
            s.catchUpLast = game->AI->AITick;
        } else if (asyncReady) {
            AsyncFinish(f);
            unsigned long long dt = Now() - t0 + tw;
            s.cost.copyNs += dt;
            s.cost.snapNs += dt;
            s.cost.snapMax = dt > s.cost.snapMax ? dt : s.cost.snapMax;
        } else {
            s.asyncMissed += s.async;
            ClosePoint(f);
        }
        if (s.diffDir)
            DiffRender(f - 1);
    }
    if (s.split && s.checkPages)
        StaticCheck(s.checkPages);
    Record(game, f);
    if (CatchingUp(game->AI->AITick)) {
        Rec(f).valid = 0;                   // no point: not a rollback's target (nor reached through)
    } else if (s.catchUpUntil > 0 && game->AI->AITick >= s.catchUpUntil) {
        if (s.catchUpSkipped)
            HostLog("rollback", "catch-up to AI tick %d: %u frames took no point (to AI tick %d)", s.catchUpUntil,
                    s.catchUpSkipped, s.catchUpLast);
        s.catchUpUntil = 0;
        s.catchUpSkipped = 0;
    }
    s.cur = f;
    if (s.fenceSnap >= 0)
        FenceSnap();                        // round FR: a free ride's restarted ring's first point as a snapshot
    s.diffCur = s.diffDir ? f + 1 : 0;
    if (!s.confirmedSet)                    // the stand-in: the sync test's window (or the lag) is not confirmed
        s.confirmed = game->AI->AITick - (s.gateLag >= 0 ? s.gateLag : s.depth);
    if (s.depth > 0)
        SyncTest(game, f);
    else if (s.request >= 0 && s.onlineDepth)
        OnlineRollback(game, f);
    GateBegin(game);
    PcSndSeamFrameBegin(f);                 // the first run of frame f: its sound calls are recorded
    unsigned long long dt = Now() - t0;
    s.cost.frames++;
    s.cost.totalNs += dt;
    s.cost.totalMax = dt > s.cost.totalMax ? dt : s.cost.totalMax;
    if (s.logEvery > 0 && s.cost.frames >= (unsigned int)s.logEvery) {
        LogCost("last frames", s.cost);
        AddCost(s.total, s.cost);
        memset(&s.cost, 0, sizeof s.cost);
    }
}

/**
 * The hook update_end (cGame::update's end): a results tick's tables are the player's own again (pc/net/race.cpp,
 * round RP1: a replay frame restored with no tick after it), the results gate puts a held state back and logs the
 * game-flow changes; last (round CF), a leave asked inside the frame is made (PcRaceFrameEnd).
 * SSX3_ROLLBACK_RENDER=0: a first-run frame's sound calls are all recorded (pc/net/sndseam.cpp; the render's calls
 * that follow are not the frame's); by default the render's are too, up to the main wait (MainWaits) or the next
 * frame's entry: re-simulated frames run their render.
 * @param game the game module
 */
extern "C" void PcHook_update_end(struct cGame* game)
{
    PcRaceTickTablesOut();                  // round RP1: a replay frame restored, no tick after it (pc/net/race.cpp)
    if (!s.inResim) {
        PcHeapGuardTick();                  // SSX3_HEAP_GUARD (a test switch; pc/heapguard.cpp, round N11)
        PcNetGlueMusicTrace("a game frame");    // round MU: the music's trace (pc/net/netglue.cpp)
    }
    if ((s.on > 0 || s.gateOnly) && game && game->AI)
        GateEnd(game);
    if (s.active && !s.inResim && game) {
        ReadReady(game, Rec(s.cur).readyUpdate);
        Rec(s.cur).pausedEnd = game->IsStreamPaused;
    }
    if (!s.inResim && !s.resimRender)       // (with the render re-run: at the main wait, MainWaits)
        PcSndSeamUpdateEnd();
    if (s.diffDir && s.active && s.inResim) {
        if (s.inOnline || (s.resimFrame == s.wrongF && s.wrongF)) {
            unsigned int slot = s.resimFrame % s.ring;  // a correction (round N0A5): the frame's corrected state is
            CopySet(s.diffEnd[slot]);                   // its reference from now on
            s.diffEndOf[slot] = s.resimFrame + 1;
        } else if (!s.inWrong) {                        // (a wrong re-simulation is not compared)
            DiffResim(s.resimFrame, s.resimFrame - s.diffGroup);
        }
    } else if (s.diffDir && s.active && s.diffCur) {
        unsigned int slot = (s.diffCur - 1) % s.ring;
        CopySet(s.diffEnd[slot]);
        s.diffEndOf[slot] = s.diffCur;
    }
    PcRaceFrameEnd(game);                   // round CF: a leave asked in the frame, made between frames (race.cpp)
}

/**
 * The hook frustum_walk (FrustumIntersector's ctor, after the occlusion views and VU0's matrices): round RX, a
 * re-simulated frame's dropped render skips the walk of the world's cells, half its time. The walk's lists (instances,
 * patches, fog volumes, light halos) are read by the render alone: drawn models, patches, fog and halos, and through
 * the drawn models' real-time lights the world light cache (cWorldLightMan: an LRU of 32 entries, its overlap lists
 * and painter query), which only cGraphicsMan::RenderModel asks (a rider's update intersects its own overlap list).
 * The lean render still asks for those lights (ROLLBACK.md 12.4: the entries decide later drawn frames' colours), so
 * the lists get the lit instances (flag 0x4000) the first run's walk found for this view (PcRollbackFrustumDone), each
 * whose record still holds what it held then: the same queries in the same order. A view the first run did not
 * record, or one with more lit instances than kLitMax, is walked. SSX3_ROLLBACK_WALK=1 walks every view.
 * @param fi the intersector being constructed (its lists empty)
 * @return 1 to skip the walk
 */
extern "C" int PcHook_frustum_walk(struct FrustumIntersector* fi)
{
    if (!s.inRender || s.walk)
        return 0;
    const sFrameRec& r = Rec(s.resimFrame);
    const unsigned int view = s.resimViews++;
    if (r.litFull || view >= r.litViews) {
        s.walksKept++;
        return 0;
    }
    for (unsigned int i = 0; i < r.litN; i++) {
        const sLitRec& l = r.lit[i];
        if (l.view != view)
            continue;
        if (l.inst->m_RID != l.rid || l.inst->m_iFlags != l.flags || l.inst->m_pActiveNode != l.node) {
            s.litDropped++;
            continue;
        }
        if (l.crossing)
            fi->instancescrossing[fi->numinstancescrossing++] = l.inst;
        else
            fi->instancesinside[fi->numinstancesinside++] = l.inst;
        s.litReplayed++;
    }
    s.walksSkipped++;
    return 1;
}

/**
 * Round RX, from GfxFrustumListsDone (host/gfx/frustumlists.cpp: a view's walk ended): in a first run's render, the
 * view's lit instances go into the frame's record, for its re-simulations' skipped walks (frustum_walk).
 * @param fi the finished query
 */
extern "C" void PcRollbackFrustumDone(const struct FrustumIntersector* fi)
{
    if (s.on <= 0 || !s.active || s.inResim || s.walk || !s.rec)
        return;
    sFrameRec& r = Rec(s.cur);
    if (r.litFull)
        return;
    if (r.litViews == 255) {
        r.litFull = 1;
        return;
    }
    const unsigned char view = r.litViews++;
    for (int c = 0; c < 2; c++) {
        const int n = c ? fi->numinstancescrossing : fi->numinstancesinside;
        tInstanceRecord* const* list = c ? fi->instancescrossing : fi->instancesinside;
        for (int i = 0; i < n; i++) {
            tInstanceRecord* inst = list[i];
            if (!(inst->m_iFlags & 0x4000))
                continue;
            if (r.litN >= kLitMax) {
                r.litFull = 1;
                return;
            }
            sLitRec& l = r.lit[r.litN++];
            l.inst = inst;
            l.rid = inst->m_RID;
            l.flags = inst->m_iFlags;
            l.node = inst->m_pActiveNode;
            l.view = view;
            l.crossing = (unsigned char)c;
        }
    }
}

extern "C" int PcHook_world_pages(struct cWorldCache* cache)
{
    (void)cache;
    return s.inResim;
}

extern "C" int PcHook_stream_refresh(struct cWorldView* view)
{
    (void)view;
    return s.inResim;
}

/**
 * The hook stream_focus (cGameViewMan::updateStreamFocus, from cGame::update and cGame::render): a re-simulated frame
 * keeps the stream foci (the live streamer's: moving them back to its camera would shrink the streamed distance) and
 * sets each camera's readiness as its first run's update or render left it, so the render's stream focus check
 * (cGame::render's cStreamPause::StreamFocusRender) decides as it did then.
 * @param views the view manager
 * @return nonzero: skip the cameras' update
 */
extern "C" int PcHook_stream_focus(struct cGameViewMan* views)
{
    if (!s.inResim)
        return 0;
    const int* ready = s.inRender ? Rec(s.resimFrame + 1).ready : Rec(s.resimFrame).readyUpdate;
    for (unsigned int i = 0; i < views->m_uiNumView && i < 2; i++)
        if (views->PlayerCamera[i])
            views->PlayerCamera[i]->bStreamIsReady = ready[i];
    return 1;
}

/**
 * The hook stream_pause (cGame::update's stream pause): a re-simulated frame pauses exactly when its first run did
 * (the page table it would read is the restored one, and the page work is skipped); with SSX3_SYNCTEST_PAUSE=N every
 * Nth first-run race frame pauses, so the sync test covers paused frames on a route without stalls.
 * @param game   the game module
 * @param forced receives 1 (pause, no streamer flush), 2 (no pause), or stays 0 (the game decides)
 */
extern "C" void PcHook_stream_pause(struct cGame* game, int* forced)
{
    (void)game;
    if (s.inResim)
        *forced = Rec(s.resimFrame).paused ? 1 : 2;
    else if (s.active && s.testPause > 0 && s.cur % (unsigned int)s.testPause == (unsigned int)s.testPause - 1)
        *forced = 1;
}

/**
 * The online layer's confirmed tick: every tick up to @p aiTick has its final inputs (the results gate checks that the
 * finish tick is at or before it when it releases, kGateDelay ticks after). The first call turns the sync test's
 * stand-in off.
 * @param aiTick the newest confirmed AI tick
 */
extern "C" void PcRollbackConfirm(int aiTick)
{
    s.confirmed = aiTick;
    s.confirmedSet = 1;
}

extern "C" void PcRollbackFence(const char* why)
{
    (void)why;
    if (s.on > 0 && s.active && !s.inResim)
        s.fence = 1;
}

extern "C" int PcRollbackResimulating(void)
{
    return s.inResim;
}

extern "C" unsigned int PcRollbackFrameNo(void)
{
    return s.inResim ? s.resimFrame : s.cur;
}

extern "C" int PcRollbackTickInput(struct cGame* game)
{
    (void)game;
    return s.inResim;
}

extern "C" int PcRollbackTickEnd(struct cGame* game)
{
    if (s.gateOnly && !s.active && game && game->AI && s.gateAiTick >= 0 && s.finishTick < 0
        && game->mPendingStateID == kGFSM_Finishline)
        s.finishTick = game->AI->AITick;    // (the gate without a ring: as below)
    if (s.on <= 0 || !s.active || !game || !game->AI)
        return 0;
    if (s.finishTick < 0 && game->mPendingStateID == kGFSM_Finishline)
        s.finishTick = game->AI->AITick;    // cRaceHandler::OnUpdate asked for the results in this tick
    // round RX: the frame records' hashes are the sync test's (its checks, a wrong prediction's counts); online they
    // only feed the hash file's corrected lines (SSX3_STATE_HASH): without either the tick is not hashed here (the
    // session hashes every tick for its checks itself, pc/net/netgame.cpp TickHash)
    if (s.depth <= 0 && !(s.inOnline && s.hashLines)) {
        if (!s.inResim) {
            Rec(s.cur).sims++;
            return 0;
        }
        s.resimSims++;
        s.hashSkipped++;
        return 1;
    }
    unsigned int g[kStateHashGroups];
    unsigned long long th = Now();
    unsigned long long h = PcStateHash(game->AI, g);
    if (s.inResim)
        s.cost.hashNs += Now() - th;
    if (!s.inResim) {
        sFrameRec& r = Rec(s.cur);
        r.sims++;
        r.hash = h;
        memcpy(r.groups, g, sizeof g);
        return 0;
    }
    sFrameRec& r = Rec(s.resimFrame);
    s.resimSims++;
    if (s.inWrong) {                        // a wrong input: its ticks may differ (counted, not a failure)
        s.wrongTicks++;
        s.wrongDiffer += h != r.hash;
        return 1;
    }
    if (s.inOnline || (s.resimFrame == s.wrongF && s.wrongF)) {
        // an online correction (round N1B): the re-simulated tick is the frame's state now; or the predicted frame
        // that ran on from the wrong state, now corrected
        s.wrongFixed += !s.inOnline && h != r.hash;
        r.hash = h;
        memcpy(r.groups, g, sizeof g);
        if (s.inOnline)
            PcStateHashCorrected(game, h, g);   // the hash file's corrected line (round N3I)
        return 1;
    }
    char diff[400];
    int n = 0;
    for (int i = 0; i < kStateHashGroups; i++)
        if (i != kGroupBx && g[i] != r.groups[i] && n < (int)sizeof diff - 24)
            n += snprintf(diff + n, sizeof diff - n, " %s", PcStateHashGroupName(i));
    if (n) {
        diff[n] = 0;
        s.failures++;
        if (s.reports++ < kMaxReports)
            HostLog("rollback", "SYNC TEST FAILED: AI tick %d (race tick %d), frame %u re-simulated: state hash "
                    "%016llx, first run %016llx; groups:%s", game->AI->AITick, game->AI->EventTimerTick,
                    s.resimFrame, h, r.hash, diff);
        if (s.fatal)
            HostFatal("rollback", "SSX3_SYNCTEST_FATAL: the sync test failed");
    }
    return 1;
}

extern "C" void PcRollbackOnline(int maxDepth)
{
    // round N1J: without the sound seam a re-simulation re-runs the sound calls against the live library and its
    // banks stay in the set, which crashed a client in EA's mixer (ROLLBACK.md §6.1); only an explicit SSX3_SNDSEAM=0
    // (a comparison) may roll back without it
    const char* e = getenv("SSX3_SNDSEAM");
    if (!PcSndSeamOn() && !(e && *e && !atoi(e)))
        HostFatal("rollback", "online rollback without the sound seam (pc/net/sndseam.cpp RollsBack)");
    if (!PcSndSeamOn() && s.onlineDepth == 0)
        HostLog("rollback", "SSX3_SNDSEAM=0: online rollback without the sound seam (a comparison: sound calls "
                "re-run, the banks in the set)");
    s.onlineDepth = maxDepth < 1 ? 1 : maxDepth > kMaxDepth ? kMaxDepth : maxDepth;
    s.request = -1;
    s.catchUpUntil = 0;
    // round HD: the online statistics are the race's (a load or a reload's): an earlier race's requests past the
    // ring are not this one's (the session's backstop compares the count, pc/net/netgame.cpp PcNetTickEnd)
    s.onlineRollbacks = s.onlineFrames = s.onlineTooDeep = 0;
    s.reachMin = 0;                         // round RX: the reach the session's hold reads, this race's
    s.reachSum = 0;
    s.reachN = 0;
    s.requestDropped = s.preRing = 0;
    s.fenced = 0;
    s.fenceSnap = -1;
    s.fencedLost = 0;
    s.lateLost = 0;
    if (s.on <= 0)
        Init();                             // on now even without SSX3_ROLLBACK / SSX3_SYNCTEST
}

extern "C" void PcRollbackOff(void)
{
    const char* e;
    if (s.on <= 0 || !s.onlineDepth || s.depth > 0 || ((e = getenv("SSX3_ROLLBACK")) && atoi(e)))
        return;
    if (s.asyncPending)
        AsyncWait(s.frame);                 // (a worker copy still writing a point)
    if (s.active)
        Deactivate();
    Summary("the online race's end");
    unsigned long long freed = s.ringBytes;
    for (unsigned int i = 0; i < kRing; i++) {
        free(s.copies[i]);
        free(s.has[i]);
        s.copies[i] = 0;
        s.has[i] = 0;
        s.capPages[i] = s.pts[i] = 0;
    }
    if (s.snapTaken || s.snapMissed)
        HostLog("rollback", "online snapshots: %u kept (%u missed: no point of that tick), %u restores, %u dropped; "
                "%.1f MB, copies %.2f ms on average, %.2f at most", s.snapTaken, s.snapMissed, s.snapRestores,
                s.snapDropped, s.snapBytes / 1048576.0, s.snapTaken ? s.snapNs / 1e6 / s.snapTaken : 0.0,
                s.snapMaxNs / 1e6);
    for (int i = 0; i < kMaxSnaps; i++) {   // round N4
        free(s.snaps[i].buf);
        memset(&s.snaps[i], 0, sizeof s.snaps[i]);
    }
    freed += s.snapBytes;
    s.snapBytes = s.snapNs = s.snapMaxNs = 0;
    s.snapTaken = s.snapMissed = s.snapRestores = s.snapDropped = 0;
    free(s.image);
    free(s.dyn);
    free(s.convLog);
    free(s.pageHash);
    free(s.ordOf);
    s.image = 0;
    s.dyn = s.convLog = s.pageHash = s.ordOf = 0;
    s.ringBytes = 0;
    s.on = 0;
    s.onlineDepth = 0;
    s.confirmedSet = 0;
    s.finishTick = -1;
    s.request = -1;
    HostLog("rollback", "off: the online race is over (%.1f MB of points freed; a later race is offline)",
            freed / 1048576.0);
}

extern "C" void PcRollbackGateOnly(void)
{
    const char* e;
    if (s.on < 0)
        Init();
    if (s.on > 0 || s.gateOnly)
        return;                             // (a ring's gate runs already: SSX3_ROLLBACK, SSX3_SYNCTEST)
    s.gate = (e = getenv("SSX3_ROLLBACK_GATE")) && *e ? atoi(e) : 1;
    s.from = AIS_Countdown;
    s.finishTick = -1;
    s.lastState = -1;
    s.gateAiTick = -1;
    s.gateOnly = 1;
    HostLog("rollback", "the results gate without a ring: the results %d AI ticks after the finish%s", kGateDelay,
            s.gate ? "" : " (off: SSX3_ROLLBACK_GATE=0)");
}

extern "C" int PcRollbackRequest(int aiTick)
{
    if (s.on > 0 && !s.active && s.onlineDepth && s.fenced && s.fencedLost++ < 8)
        HostLog("rollback", "online: a correction to AI tick %d while a free ride's section commit settles: no ring to "
                "take it (a tick begun on predicted inputs after the commit)", aiTick);     // round FR: never expected
    if (s.on > 0 && !s.active && s.onlineDepth && !s.fenced && s.lateLost++ < 8)
        HostLog("rollback", "online: a correction to AI tick %d with no ring (it ends at the finish line; the "
                "podium's queue at AI tick %d, -1 none): not rolled back (the state hashes check what it would have "
                "changed)", aiTick, PcNetPodiumQueueTick());      // round PQ (docs/online/ROLLBACK.md section 17)
    if (s.on <= 0 || !s.active || !s.onlineDepth)
        return kPcRollbackInactive;
    if (aiTick == 0 && s.frame > s.base && Rec(s.base).valid && Rec(s.base).aiTick == 1
        && OldestFrame(s.frame) == s.base) {
        // round HD: AI tick 0 is the race's or a heat's first tick, its pre-race: the ring's first point is the
        // countdown's first frame (AI tick 1). Its pads are neutral on every machine (inputs not live: the server
        // closes it with every pad released), so what a correction there changes is a flag (a slot on AUTO from the
        // start, round OM1a): the ticks from the ring's first point are re-simulated with it. Before HD it was a
        // rollback past the ring: a desync at the start, every client's when a slot started on the bot.
        if (s.preRing++ < 4)
            HostLog("rollback", "online: a rollback to AI tick 0 (the pre-race's tick, before the ring's first "
                    "point): from AI tick 1, the countdown's first frame");
        aiTick = 1;
    }
    if (s.frame > s.base && aiTick < Rec(OldestFrame(s.frame)).aiTick) {
        TooDeep(aiTick, s.frame);           // (the next frame's entry could not reach it either)
        return kPcRollbackOutOfRing;
    }
    if (s.request < 0 || aiTick < s.request)
        s.request = aiTick;
    return kPcRollbackQueued;
}

extern "C" int PcRollbackGateTick(void)
{
    if (s.on <= 0 || !s.active || !s.onlineDepth || !s.gate || s.finishTick < 0)
        return -1;
    return s.finishTick + kGateDelay;
}

extern "C" void PcRollbackCatchUp(int untilAiTick)
{
    s.catchUpUntil = untilAiTick > 0 ? untilAiTick : 0;
    s.catchUpSkipped = 0;
}

extern "C" int PcRollbackRingTicks(void)
{
    if (s.on <= 0 || !s.active || s.frame <= s.base)
        return 0;
    const int reach = Rec(s.frame - 1).aiTick - Rec(OldestFrame(s.frame)).aiTick;
    if (s.onlineDepth && s.frame - s.base >= s.ring && !s.inResim) {
        s.reachMin = !s.reachN || reach < s.reachMin ? reach : s.reachMin;   // (round RX: once the ring has filled)
        s.reachSum += (unsigned int)reach;
        s.reachN++;
    }
    return reach;
}

extern "C" int PcRollbackRingTicksNext(void)
{
    if (s.on <= 0 || !s.active || s.frame <= s.base || s.frame + 1 - s.base <= s.ring - 2)
        return 0;
    unsigned int o = s.frame + 1 - (s.ring - 2);        // OldestFrame at the next frame's entry
    while (o < s.frame - 1 && Rec(o).stale)
        o++;
    return Rec(s.frame - 1).aiTick + 1 - Rec(o).aiTick;
}

extern "C" void PcRollbackOnlineStats(unsigned int* rollbacks, unsigned int* frames, unsigned int* tooDeep)
{
    *rollbacks = s.onlineRollbacks;
    *frames = s.onlineFrames;
    *tooDeep = s.onlineTooDeep;
}

extern "C" int PcRollbackSnapKeep(int raceTick, int aiTick)
{
    return PcRollbackSnapKeepWhy(raceTick, aiTick, "its hash the server's");
}

extern "C" int PcRollbackSnapKeepWhy(int raceTick, int aiTick, const char* why)
{
    if (s.on <= 0 || !s.active || !s.packed || !s.onlineDepth || s.snapMax <= 0 || s.inResim || raceTick <= 0
        || aiTick < 0 || s.cur < s.base)
        return 0;
    const sSnap* newest = SnapNewest();
    if (newest && raceTick < newest->raceTick + s.snapEvery)
        return 0;
    if (Rec(s.cur).valid && Rec(s.cur).ai == s.ai && Rec(s.cur).aiTick <= aiTick)
        return -1;                          // round N4B: the frame after it is not entered yet (a watcher's hash)
    // the point holding the state after aiTick: the oldest frame entered at aiTick + 1 (as a rollback's target)
    unsigned int g = ~0u;
    for (unsigned int k = 0; k <= s.cur - s.base && k < s.ring - 2; k++) {
        const sFrameRec& r = Rec(s.cur - k);
        if (!r.valid || r.ai != s.ai || r.aiTick <= aiTick)
            break;
        if (r.aiTick == aiTick + 1)
            g = s.cur - k;
    }
    if (g == ~0u || Rec(g).stale) {
        if (s.snapMissed++ < 5)             // (a catch-up's frames take no point; a stale one is an older timeline's)
            HostLog("rollback", "online: no snapshot of race tick %d: %s (frames %u .. %u, AI ticks %d .. %d)",
                    raceTick, g == ~0u ? "no point of AI tick + 1 in the ring" : "its point is stale", s.base, s.cur,
                    Rec(s.cur - (s.cur - s.base < s.ring - 3 ? s.cur - s.base : s.ring - 3)).aiTick, Rec(s.cur).aiTick);
        return 0;
    }
    unsigned long long t0 = Now();
    unsigned char pads[kPcRaceSnapBytes];
    if (!PcRaceSnapGet(raceTick, pads, sizeof pads)) {
        if (s.snapMissed++ < 5)
            HostLog("rollback", "online: no snapshot of race tick %d: the race no longer holds its pads", raceTick);
        return 0;
    }
    sSnap* p = 0;                           // an empty one, else the oldest
    for (int i = 0; i < s.snapMax; i++)
        if (!p || (p->raceTick > 0 && (s.snaps[i].raceTick <= 0 || s.snaps[i].raceTick < p->raceTick)))
            p = &s.snaps[i];
    unsigned int slot = g % s.ring;
    unsigned long long bytes = PackedBytes(s.pts[slot]);
    if (p->cap < bytes) {
        unsigned long long cap = bytes + bytes / 4;
        char* b = (char*)realloc(p->buf, (unsigned int)cap);
        if (!b) {
            HostLog("rollback", "online: no host memory for a snapshot of %.1f MB: none kept", bytes / 1048576.0);
            return 0;
        }
        s.snapBytes += cap - p->cap;
        p->buf = b;
        p->cap = cap;
    }
    memcpy(p->pads, pads, sizeof pads);
    memcpy(p->buf, s.copies[slot], (unsigned int)bytes);
    p->raceTick = raceTick;
    p->aiTick = aiTick + 1;
    p->finishTick = Rec(g).finishTick;
    p->frame = g;
    p->pts = s.pts[slot];
    unsigned long long dt = Now() - t0;
    s.snapNs += dt;
    s.snapMaxNs = dt > s.snapMaxNs ? dt : s.snapMaxNs;
    if (s.snapTaken++ < 3)
        HostLog("rollback", "online: the snapshot of race tick %d (%s): %u arena pages, %.1f MB, %.2f ms; %d kept "
                "every %d ticks", raceTick, why, p->pts, bytes / 1048576.0, dt / 1e6, s.snapMax, s.snapEvery);
    return 1;
}

extern "C" int PcRollbackSnapRestore(struct cGame* game, int* raceTick)
{
    sSnap* p = SnapNewest();
    if (s.on <= 0 || !s.active || !s.packed || !s.onlineDepth || !p || !game || game->AI != s.ai || s.inResim) {
        HostLog("rollback", "online: no snapshot restore: %s", !p ? "no snapshot" : !s.active ? "the ring is off"
                : "not an online ring of this race");
        return -1;
    }
    if (!PcSndSeamCovers(p->frame)) {       // round N4B: the abandoned timeline's sounds are not all known
        HostLog("rollback", "online: the sound seam's start log no longer reaches the snapshot of race tick %d (frame "
                "%u): not used", p->raceTick, p->frame);
        return -1;
    }
    if (!PlatAudioHold(1)) {
        s.deferred++;
        return 0;                           // the sound thread is busy: at a later frame
    }
    unsigned long long t0 = Now();
    AsyncWait(s.frame);                     // a worker copy of the next point is the old timeline's: not used
    PcSndSeamUpdateEnd();                   // (the last frame's render calls: recorded with it; this frame's: not)
    cAppMan* app = cAppMan_TheAppMan;
    unsigned int off = Keep(s.keepA, s.nkeepA, 0, 1);
    Keep(s.keepB, s.nkeepB, off, 1);
    KeepNotes(1);
    unsigned char pads[2][kPadBytes];       // the frame's pads (preUpdate's) and cAppMan's clocks stay live
    for (int i = 0; i < 2; i++)
        memcpy(pads[i], SSXApp->InputPads[i], kPadBytes);
    int liveTick = app->Tick, liveTimer = app->TimerTick, liveFrames = GrMan->getCurrentFrameCount();
    float liveFrac = app->FracTick;
    PackedPutFrom(p->buf, p->pts);
    Keep(s.keepA, s.nkeepA, 0, 0);
    Keep(s.keepB, s.nkeepB, off, 0);
    KeepNotes(0);
    for (int i = 0; i < 2; i++)
        memcpy(SSXApp->InputPads[i], pads[i], kPadBytes);
    app->Tick = liveTick;
    app->TimerTick = liveTimer;
    app->FracTick = liveFrac;
    Gfx()->setFrameCount(liveFrames);
    PcRaceSnapPut(p->raceTick, p->pads, sizeof p->pads);
    int stopped = PcSndSeamForget(p->frame);    // round N4B: the sounds the abandoned frames started
    PcStateHashRestored(p->aiTick);             // (the hash file: the re-run ticks are corrections)
    PlatAudioHold(0);
    // the ring: no frame of the abandoned timeline is a target; the next entry takes the first point after it
    for (unsigned int i = 0; i < kRing; i++)
        s.rec[i].valid = 0;
    Rec(s.cur).aiTick = game->AI->AITick;   // (the entry's check: a smaller AI tick is a new race)
    s.base = s.frame;
    s.request = -1;
    s.finishTick = p->finishTick;
    s.lastState = game->mCurrentStateID;    // (the transitions' log: the snapshot's game flow state)
    s.snapRestores++;
    if (game->AI->AITick != p->aiTick)
        HostLog("rollback", "online: the snapshot's AI tick is %d, not %d", game->AI->AITick, p->aiTick);
    HostLog("rollback", "online: back to the snapshot of race tick %d (AI tick %d; %u arena pages; game flow state "
            "%d; %d sounds of the frames after it stopped) in %.2f ms", p->raceTick, p->aiTick, p->pts,
            game->mCurrentStateID, stopped, (Now() - t0) / 1e6);
    *raceTick = p->raceTick;
    return 1;
}

extern "C" void PcRollbackSnapDrop(int raceTick)
{
    SnapDrop(raceTick, "the resynchronisation from it desynchronised again");
}

// ---- round K12b: the snapshot join (pc/net/snapjoin.cpp; docs/online/CTM3_TECH.md 5.6) -----------------------------

extern "C" int PcRollbackJoinSet(cGame* game, PcJoinSet* out)
{
    memset(out, 0, sizeof *out);
    if (s.on <= 0 || (s.active && (!s.split || !s.packed)) || (!s.active && !game))
        return 0;
    if (!s.active)
        BuildRanges(game);                  // (the joiner before its ring: Activate builds them again)
    if (s.nset < 1 || s.nset > kPcJoinMaxRanges)
        return 0;
    out->nset = s.nset;
    for (int i = 0; i < s.nset; i++) {
        out->lo[i] = s.set[i].lo;
        out->hi[i] = s.set[i].hi;
    }
    unsigned int lo, hi, poolLo, poolHi;
    PlatArenaRange(&lo, &hi);
    PlatPresPoolRange(&poolLo, &poolHi);
    out->arenaLimit = poolLo > s.set[0].lo && poolLo < hi ? poolLo : hi;
    unsigned int h = 2166136261u;           // the kept-live ranges' list (compared, logged: K0 found them equal)
    for (int i = 0; i < s.nkeepA + s.nkeepB; i++) {
        const sRange& k = i < s.nkeepA ? s.keepA[i] : s.keepB[i - s.nkeepA];
        h = (h ^ k.lo) * 16777619u;
        h = (h ^ k.hi) * 16777619u;
    }
    out->keepHash = h;
    out->nkeep = s.nkeepA + s.nkeepB;
    return 1;
}

extern "C" int PcRollbackJoinKept(unsigned int (*out)[2], int max)
{
    const unsigned int* addr;
    const unsigned char* bytes;
    const int notes = PlatPresNotes(&addr, &bytes);
    int n = 0;
    for (int i = 0; i < s.nkeepA + s.nkeepB && n < max; i++, n++) {
        const sRange& k = i < s.nkeepA ? s.keepA[i] : s.keepB[i - s.nkeepA];
        out[n][0] = k.lo;
        out[n][1] = k.hi;
    }
    for (int i = 0; i < notes && n < max; i++, n++) {
        out[n][0] = addr[i];
        out[n][1] = addr[i] + bytes[i];
    }
    return n < max ? n : -1;
}

extern "C" const char* PcRollbackJoinKeptName(int i)
{
    return i < 0 || i >= s.nkeepA + s.nkeepB ? "noted" : i < s.nkeepA ? s.keepA[i].what : s.keepB[i - s.nkeepA].what;
}

extern "C" int PcRollbackJoinPick(int minRaceTick, PcJoinSnap* out)
{
    memset(out, 0, sizeof *out);
    out->index = -1;
    if (s.on <= 0 || !s.active || !s.split || !s.packed || !s.onlineDepth || s.inResim)
        return 0;
    int best = -1;
    for (int i = 0; i < kMaxSnaps; i++)
        if (s.snaps[i].raceTick > 0 && s.snaps[i].raceTick >= minRaceTick
            && (best < 0 || s.snaps[i].raceTick > s.snaps[best].raceTick))
            best = i;
    if (best < 0)
        return 0;
    const sSnap& p = s.snaps[best];
    SyncOrd();
    out->index = best;
    out->raceTick = p.raceTick;
    out->aiTick = p.aiTick;
    out->finishTick = p.finishTick;
    out->arenaPages = s.arenaPages;
    memcpy(out->pads, p.pads, sizeof out->pads);
    return 1;
}

extern "C" const char* PcRollbackJoinPage(const PcJoinSnap* snap, unsigned int page, unsigned int* rawHash)
{
    if (!snap || snap->index < 0 || snap->index >= kMaxSnaps || page >= s.arenaPages)
        return 0;
    const sSnap& p = s.snaps[snap->index];
    const unsigned int o = page < s.arenaPages ? s.ordOf[page] : ~0u;
    if (o != ~0u && o < s.ordKnown && o < p.pts) {
        const char* at = p.buf + s.otherBytes + (unsigned long)o * kPage;  // written before the snapshot: its copy
        *rawHash = PlatPageHash(at);
        return at;
    }
    *rawHash = s.pageHash[page];            // unwritten then: its contents at the ring's start
    return o != ~0u && o < s.ordKnown ? s.image + (unsigned long)page * kPage
                                      : (const char*)(unsigned long)(s.set[0].lo + page * kPage);
}

extern "C" const char* PcRollbackJoinRange(const PcJoinSnap* snap, int range)
{
    if (!snap || snap->index < 0 || snap->index >= kMaxSnaps || range < 1 || range >= s.nset)
        return 0;
    const char* at = s.snaps[snap->index].buf;
    for (int i = 1; i < range; i++)
        at += s.set[i].hi - s.set[i].lo;
    return at;
}

extern "C" int PcRollbackJoinApply(struct cGame* game, const PcJoinApply* a)
{
    if (s.on <= 0 || !game || !game->AI || s.inResim)
        return -1;
    if (!PlatAudioHold(1)) {
        s.deferred++;
        return 0;                           // the sound thread is busy: at a later frame
    }
    unsigned long long t0 = Now();
    if (s.active) {
        AsyncWait(s.frame);
        PcSndSeamUpdateEnd();
        Deactivate();                       // (the write protection off: the next frame starts a new ring)
    }
    cAppMan* app = cAppMan_TheAppMan;
    unsigned int off = Keep(s.keepA, s.nkeepA, 0, 1);
    Keep(s.keepB, s.nkeepB, off, 1);
    KeepNotes(1);
    unsigned char pads[2][kPadBytes];       // as PcRollbackSnapRestore: the frame's pads and the clocks stay live
    for (int i = 0; i < 2; i++)
        memcpy(pads[i], SSXApp->InputPads[i], kPadBytes);
    int liveTick = app->Tick, liveTimer = app->TimerTick, liveFrames = GrMan->getCurrentFrameCount();
    float liveFrac = app->FracTick;
    for (int i = 0; i < a->n; i++)
        memcpy((void*)(unsigned long)a->addr[i], a->data + (unsigned long)i * kPage, a->len[i]);
    Keep(s.keepA, s.nkeepA, 0, 0);
    Keep(s.keepB, s.nkeepB, off, 0);
    KeepNotes(0);
    for (int i = 0; i < 2; i++)
        memcpy(SSXApp->InputPads[i], pads[i], kPadBytes);
    app->Tick = liveTick;
    app->TimerTick = liveTimer;
    app->FracTick = liveFrac;
    Gfx()->setFrameCount(liveFrames);
    PcRaceSnapPut(a->raceTick, a->pads, kPcRaceSnapBytes);
    PcStateHashRestored(a->aiTick);
    PlatAudioHold(0);
    SnapDrop(0, "a snapshot join: this process's own timeline ends");
    s.request = -1;
    s.finishTick = a->finishTick;
    s.lastState = game->mCurrentStateID;
    if (game->AI->AITick != a->aiTick)
        HostLog("rollback", "snapshot join: the AI tick is %d, not the snapshot's %d", game->AI->AITick, a->aiTick);
    HostLog("rollback", "snapshot join: %d blocks put back (race tick %d, AI tick %d) in %.2f ms; the next frame "
            "starts a new ring", a->n, a->raceTick, a->aiTick, (Now() - t0) / 1e6);
    return 1;
}

namespace {

/** Round HS: the state a heat's end left, while the scene runs on for the picture (PcRollbackPresentBegin). */
struct sPresent {
    char* buf;                      // a CopySet image of the set (0: none)
    int aiTick;                     // the AI tick it was taken after
    const cAI* ai;
    unsigned long long t0;          // when it was taken
} sPres;

} // namespace

/**
 * Round HS (docs/online/MODES_ONLINE.md section 24): after an online heat's end the scene runs on for the picture.
 * The set (every range a rollback restores) is copied now, once the ring has ended (the finish line's flow, E + 1),
 * the frames after it simulate presentation ticks that no hook records, sends or hashes (PcRollbackPresenting), and
 * PcRollbackPresentEnd puts the copy back before the next heat's restart: the restart starts from the state it
 * started from before, on every machine. Only for an online client whose ring has run this race (its set is built)
 * and has ended; never during a re-simulation.
 * @return 1 when the state is kept (the caller may let frames run), 0 when not (the caller holds as before)
 */
extern "C" int PcRollbackPresentBegin(struct cGame* game)
{
    if (sPres.buf || s.on <= 0 || !s.onlineDepth || s.depth > 0 || s.active || s.inResim || s.nset <= 0
        || !s.keepBuf || !game || !game->AI || !s.setBytes)
        return 0;
    unsigned long long t0 = Now();
    sPres.buf = (char*)malloc(s.setBytes);
    if (!sPres.buf) {
        HostLog("rollback", "the heat's end: no host memory for the scene's copy (%.1f MB): the picture holds",
                s.setBytes / 1048576.0);
        return 0;
    }
    CopySet(sPres.buf);
    sPres.aiTick = game->AI->AITick;
    sPres.ai = game->AI;
    sPres.t0 = t0;
    HostLog("rollback", "the heat's end: the state after AI tick %d kept (%.1f MB in %.2f ms); the scene runs on "
            "(presentation ticks, put back before the restart)", sPres.aiTick, s.setBytes / 1048576.0,
            (Now() - t0) / 1e6);
    return 1;
}

/** Round HS: 1 while the frames simulate presentation ticks (between PcRollbackPresentBegin and End). */
extern "C" int PcRollbackPresenting(void)
{
    return sPres.buf != 0;
}

/**
 * Round HS: puts back the state PcRollbackPresentBegin kept, as a snapshot's restore does (PcRollbackSnapRestore):
 * the kept ranges stay live (the sound, the streamer, the file layer, the presentation's notes), and so do the
 * frame's pads and cAppMan's clocks. The sound thread must be idle (PlatAudioHold).
 * @return 1 when put back (or nothing was kept), 0 not now (the sound thread is busy: at a later frame)
 */
extern "C" int PcRollbackPresentEnd(struct cGame* game)
{
    if (!sPres.buf)
        return 1;
    if (!PlatAudioHold(1))
        return 0;
    unsigned long long t0 = Now();
    const int ran = game && game->AI ? game->AI->AITick - sPres.aiTick : 0;
    cAppMan* app = cAppMan_TheAppMan;
    unsigned int off = Keep(s.keepA, s.nkeepA, 0, 1);
    Keep(s.keepB, s.nkeepB, off, 1);
    KeepNotes(1);
    unsigned char pads[2][kPadBytes];
    for (int i = 0; i < 2; i++)
        memcpy(pads[i], SSXApp->InputPads[i], kPadBytes);
    int liveTick = app->Tick, liveTimer = app->TimerTick, liveFrames = GrMan->getCurrentFrameCount();
    float liveFrac = app->FracTick;
    PutSet(sPres.buf);
    Keep(s.keepA, s.nkeepA, 0, 0);
    Keep(s.keepB, s.nkeepB, off, 0);
    KeepNotes(0);
    for (int i = 0; i < 2; i++)
        memcpy(SSXApp->InputPads[i], pads[i], kPadBytes);
    app->Tick = liveTick;
    app->TimerTick = liveTimer;
    app->FracTick = liveFrac;
    Gfx()->setFrameCount(liveFrames);
    PlatAudioHold(0);
    free(sPres.buf);
    sPres.buf = 0;
    HostLog("rollback", "the heat's end: the state after AI tick %d put back (%d presentation ticks over %.2f s "
            "dropped) in %.2f ms", sPres.aiTick, ran, (t0 - sPres.t0) / 1e9, (Now() - t0) / 1e6);
    if (game && game->AI && game->AI->AITick != sPres.aiTick)
        HostLog("rollback", "the heat's end: AI tick %d after the put back, not %d", game->AI->AITick, sPres.aiTick);
    return 1;
}
