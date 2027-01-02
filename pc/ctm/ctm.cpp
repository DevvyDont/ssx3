// pc/ctm/ctm.cpp: online Conquer the Mountain, a career segment's records in and out (round K1, 2026-12-20;
// docs/online/CTM3_TECH.md 5.2, 6, 8.1, 11). Host build only; behind the race descriptor's "career 1"
// (pc/net/race.cpp): without it every function here returns at once and nothing changes.
//
// A CTM session is a chain of segments, each one server session (CTM3_TECH.md 5.2). The server's simulation is the
// only writer of a career (8.1): every machine pins the same career bytes, rides them, and the segment's authority
// (the race server; offline, the one process) writes a commit file at each commit tick.
//  - In: the descriptor names each human's career by its hash (career_rec); the career file (pc/ctm/record.h) comes
//    from SSX3_CAREER_DIR/<hash>.ssx3car (the hub's run folder from round K4; a client receives the bytes in a message
//    then). At the race's submit, after the boot's profiles, its ten records go into profile 0 (the solo career;
//    profile 1 with co-op, round K9), each record's own bolt map pointer kept (the boot's: the same bolt list), then
//    as cBESaveInterface::loadSaveProfile does: each record's visible flags restored; the race then fills the working
//    attributes (stats_max 0: pc/net/race.cpp LoadStats) and the staged uber tricks (ApplyUbers) from them, and the
//    looks are the records' own gear (no look or ubers lines with career 1). A record whose gear list differs from
//    this disc's boot record (another disc or build) is refused: the bolt map must fit it.
//  - Out: a commit every career_commit ticks (5 minutes by default) at a live tick (S20: never while a replay plays
//    back: cBEMissionInterface's replay frames hold profile 0's collect and mission words), and one at the segment's
//    end (UnpinProfiles). The authority writes <out>/career-<seq>-s<slot>.ssx3car through a temporary file
//    (SaveFsWriteAtomic) and logs a line the hub reads (round K4); a client logs its hash only, a desync alarm.
//    Round K18: one career per account: a commit's ten records carry the ridden one's account part (record.h
//    PcCtmAccountShare: money, medals, peaks, collectibles, ...); the attributes and gear stay each rider's own.
//  - The reward stream (S12): cBERewardInterface's three random picks draw BXrand, the presentation's stream, which
//    differs between machines; between the hooks career_rand(profile, 1) and (profile, 0) the career's own stream
//    stands in for it (as the scripts' cast stream does, pc/net/race.cpp script_cast), seeded from the segment's seed
//    and the career's draws so far (its ext's reward_draws), in the rollback set (one page, PcCtmRollRange).
//  - The guards: no save code in a segment (S14: career_save builds the player's own save in a host buffer, no game
//    heap; career_load refuses), no Big Challenge preview (S21: career_preview), commits only at live ticks (S20).
//  - The state hash's clock group takes the ridden record (less +0x288) and the career page (PcCtmSimHash): 0, no
//    change, without a career.
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "be/bedbprofile.h"
#include "be/beintplayer.h"
#include "be/beintmission.h"
#include "be/beintnewrace.h"
#include "be/beintsavefile.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "replay/replay.h"

#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"
#include "../net/inputlog.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "ctm.h"
#include "record.h"
#include "event.h"
#include "eventvote.h"
#include "../net/snapjoin.h"
#include "world.h"
#include "coop.h"
#include "coophud.h"
#include "coopmission.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" unsigned long strtoul(const char* s, char** end, int base);
extern "C" int atoi(const char* s);
extern "C" void exit(int code) __attribute__((noreturn));
extern "C" unsigned long long HostMonotonicNs(void);
extern "C" volatile int gHostCtlEnd;                    // host/plat/eekernel.c: SSX3_CTL's "end" (round K4)
extern "C" volatile int gHostCtlRegroup;                // and its "regroup" (round K12)
extern "C" int HostCtlCareer(int n, int* slot, char hex[65]);   // and its "career" lines (round LODGE1)
extern "C" int PcNetServerSlotState(int slot);         // pc/net/netgame.cpp (round K4)
extern "C" int PcNetServerSlotHasInput(int slot, int tick);
extern "C" int PcNetServerSlotFresh(int slot);
extern "C" int PcNetServerSlotLost(int slot, int ms);
extern "C" int PcNetServerSlotApart(int slot);
extern "C" int PcNetCareerTake(int* slot, int* kind, int* arg, int* seq, int* tick);
extern tBELocationDB cBELibrary_locationDB[];          // be/beintnewrace: the 23 locations (their peak)
extern tBEMissionInfo cBELibrary_missionInfo[];        // be/beintmission: the 88 Big Challenges (their location)
extern signed char cBELibrary_secCollectibles[];       // be/beintmission: each location's collectibles
extern "C" void* malloc(unsigned int n);
extern "C" void free(void* p);
extern cBECharProfileDB cBELibrary_profileLib[][10];    // be/belibrary, [3][10]: players 1, 2, the computers
extern "C" unsigned int BXrandom[6];                    // bx/bxrandom.cpp: the main (presentation) generator's state
extern "C" void cBxPseudoRng_Seed(unsigned int* state, unsigned int seed);
extern "C" int MEM_crc16(void* buf, int n, int seed);   // the save files' checksum (be/beintsavefile.cpp)
extern char cBELibrary_optionDB[];                      // be/belibrary: the options save's 0x288-byte block
extern "C" int PcNetSessionOn(void);                    // pc/net/netgame.cpp
extern "C" int PcNetIsServer(void);
extern "C" int PcRaceOwnTables(const unsigned char** profiles, const unsigned char** players,
                               const unsigned char** highScores);  // pc/net/race.cpp (round K1)
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBERewardInterface_awardUser(void* self, int profile, int character, int bit);
extern "C" int cBELibrary_getScoreType(int location, int event);
void* cBEAggressionInterface_getThis();
extern "C" void cBEAggressionInterface_applyAggression(void* agg, int rider1, int rider2, int event)
    __asm__("applyAggression__22cBEAggressionInterfaceii15eBEAggBehaviors");

typedef char CheckRecord[sizeof(cBECharProfileDB) == kPcCtmRecordBytes ? 1 : -1];
typedef char CheckMap[offsetof(cBECharProfileDB, mpBoltsMap) == kPcCtmBoltsMapAt ? 1 : -1];
typedef char CheckSlots[kPcCtmSlots == kPcRaceSlots ? 1 : -1];
// round K18: the ends of the account's part (record.cpp kAccount) and the rider's between them
#define CTM_AT(member, offset) typedef char CheckAt_##member[offsetof(cBECharProfileDB, member) == (offset) ? 1 : -1]
CTM_AT(mDifficulty, 0x280);         // the rider's from here,
CTM_AT(mMoney, 0xAC4);              // the account's again,
CTM_AT(mCharacterID, 0xBC0);        // the rider's,
CTM_AT(mRiderBest, 0xDE4);          // the account's,
CTM_AT(unk_F10, 0xF10);             // (unused),
CTM_AT(mAwardsReceived, 0xF28);     // the account's,
CTM_AT(mRewards, 0xF30);            // and to the end

int PcHubScratchOwn(const unsigned char** records, const unsigned char** player);   // pc/hub/hublodge.cpp (K7)

namespace {

enum {
    kCareers = 2,                   ///< profiles 0 and 1 (co-op's second career: round K9)
    kProfileSaveBytes = 0x9B61,     ///< cBESaveInterface::getSaveProfileSize: name, ten records, flag byte, checksum
    kGameSaveBytes = 0xCCC,         ///< cBESaveInterface::getSaveGameSize: options, top-5 tables, player bits, sum
    kSaveSeed = 64490,              ///< MEM_crc16's seed in both saves
    kPlayerBytes = 0x1C,            ///< sizeof(cBEPlayerDB)
    kProfileBytes = 10 * kPcCtmRecordBytes,
    kOptionBytes = 0x288,
    kHighScoreBytes = 2600,
    kDeferLog = 600,                ///< a commit deferred this many ticks is logged (S20: a replay playing back)
    kAwardTests = 8,                ///< SSX3_CTM_AWARD_TEST's entries
    kBERewardInterface = 13,        ///< cBE_getInterface's reward interface (main/gamemode.cpp raceFinish's)
    kBESaveInterface = 5,           ///< cBE_getInterface's save interface (movie/movieplayer.cpp's)
    kDropGraceMs = 5000,            ///< round K4: an absent human holds the world this long before the drop ends it
    kDropGraceEventMs = 11000,      ///< round K15: ... an event: longer, as its drop loses the event for everyone in
                                    ///< it (a client gives its server up after 10 s; the partner's holds for 15:
                                    ///< pc/net/netgame.cpp kHoldMaxMs)
    kLostMs = 3000,                 ///< round CTMDROP1: a player silent this long at an event's end is not waited for
    kTravelLocations = 22           ///< round K4: a Transport's targets, locations 0-21 (22 is the debug track)
};

/** Simulation state: restored with the game by the rollback (one page, PcCtmRollRange). */
struct Sim {
    int on;                         ///< a career segment runs
    unsigned int stream[kCareers][6];   ///< each career's reward stream (cBxPseudoRng)
    unsigned int draws[kCareers];   ///< draws on it this segment
    int depth, cur;                 ///< career_rand's scope: nesting, the profile drawing
    unsigned int saved[6];          ///< BXrandom while a career stream stands in for it
    unsigned int seq;               ///< the segment's commits so far
    int nextCommit;                 ///< the segment tick from which the next interval commit is due
    int startAi;                    ///< the AI tick of the segment's first simulated tick (-1: none yet)
    int last;                       ///< the segment tick last simulated (its ticks: AI ticks since startAi)
    int stationSkipped;             ///< round K6: the descriptor's career_skip_station passed (a bit a rider: round COLODGE)
    unsigned int won[kCareers];     ///< round K18b: the medals each ridden rider won its item for (record.h ItemsWon)
    int ver[kCareers];              ///< round LODGE1: the career each rides: 0 as loaded, n its nth lodge visit's
    char pad[4096 - 4 - kCareers * 6 * 4 - kCareers * 4 - 8 - 6 * 4 - 4 - 4 - 8 - 4 - kCareers * 4 - kCareers * 4];
} __attribute__((aligned(4096)));
Sim sSim;

/** The segment's settings (the descriptor's, the careers as loaded): not simulation state, never rolled back. */
struct Cfg {
    int on;                         ///< pinned: from PcCtmLoad to PcCtmSegmentEnd
    int ended;
    int interval;                   ///< ticks between commits
    unsigned int seed;              ///< the descriptor's seed
    int slot[kCareers];             ///< each career's human slot (-1: none)
    int character[kCareers];
    PcCtmCareer* career;            ///< [kCareers] as loaded (their ext is the commits' base; Heap)
    PcCtmCareer* now;               ///< a commit's career being built (Heap)
    unsigned char* commit;          ///< a commit file being built (kPcCtmFileMax; Heap)
    char out[kSaveFsPathMax];       ///< the commit files' folder (the authority's)
    int writer;                     ///< 1: this process writes commit files (the server, or offline)
    int deferredLogged;
    int randLogs;
    int skipCmd, skipLocation;      ///< round K6: the descriptor's career_skip_station
    int guardTick;                  ///< SSX3_CTM_GUARD_TEST's segment tick (-1: none)
    int awards;                     ///< SSX3_CTM_AWARD_TEST's entries
    int award[kAwardTests][2];      ///< each: the segment tick, the award (tAwardID)
    int location;                   ///< round K4: the descriptor's location (an event's course; a world's start)
    int start;                      ///< round K4: the descriptor's start point (a world's)
    int coop;                       ///< round K9: "career 2", the co-op world (two careers, shared credit)
};
Cfg sCfg;

/** Round K4: the solo drop (PcCtmDropHold); per process, never rolled back. */
struct Drop {
    unsigned long long since;       ///< the human's absence's start (HostMonotonicNs; 0: present)
    int graceMs;                    ///< SSX3_CTM_DROP_MS (default kDropGraceMs)
    int bot;                        ///< SSX3_CTM_DROP_BOT=1 (tests): the server's bot rides on, as before round K4
    int done;                       ///< the segment was ended here
    unsigned long long regroupNs;   ///< round K12: SSX3_CTL's regroup asked (0: none)
};
Drop sDrop;

/**
 * Round K3: each slot's career file as pinned (the input log's version 3 carries them) and a re-run's careers from its
 * log (PcCtmProvide: taken in place of SSX3_CAREER_DIR's files). Heap blocks of kPcCtmFileMax; sizes 0: none.
 */
struct Files {
    unsigned char* pinned[kCareers];
    unsigned int pinnedSize[kCareers];
    unsigned char* given[kCareers];
    unsigned int givenSize[kCareers];
};
Files sFiles;

/**
 * Round LODGE1: the careers a rider brought back from its lodge in this segment (PcCtmSwapGive), in their order; the
 * simulation's Sim::ver says which one a tick rides (a rollback over the swap goes back to the one before). Kept over
 * a reload of the same segment (a client back from its lodge): `key` is the segment's (its seed and career hashes).
 */
struct Swaps {
    unsigned int key;
    int n[kCareers];
    PcCtmCareer* c[kCareers][kPcCtmSwaps];
};
Swaps sSwaps;
int sCtlSeen;                       // the server: SSX3_CTL's career lines taken so far

/** The career that profile @p p rides at this tick: its commits' base (their ext, their hash). */
const PcCtmCareer& Base(int p)
{
    const int v = sSim.ver[p];
    return v > 0 && v <= sSwaps.n[p] ? *sSwaps.c[p][v - 1] : sCfg.career[p];
}

/** That career's reward_draws. */
unsigned int DrawsOf(const PcCtmCareer& c)
{
    int len = 0;
    const char* d = PcCtmExtGet(&c, "reward_draws", &len);
    return d ? (unsigned int)strtoul(d, 0, 10) : 0;
}

/** Profile @p p's reward stream from the segment's seed and its career's @p draws. */
void SeedStream(int p, unsigned int draws)
{
    cBxPseudoRng_Seed(sSim.stream[p], sCfg.seed ^ 0xC2B2AE35u ^ (0x27D4EB2Fu * (unsigned int)(p + 1))
                                          ^ (0x165667B1u * draws));
}

/** The player's own save, built for the card while a segment runs (career_save; Heap). */
unsigned char* sOwnSave;

/**
 * @p n bytes on the host heap, once (host buffers over 64 KB stay out of the image: docs/port/BOOT.md "Memory
 * layout"). @return the block
 */
void* Heap(void** p, unsigned int n)
{
    if (!*p && !(*p = malloc(n)))
        HostFatal("ctm", "no memory for %u bytes", n);
    return *p;
}

/** Appends printf output to @p buf (@p size) at @p n, as PcRaceFormat's lines. @return the new length */
int Add(char* buf, int size, int n, const char* fmt, ...) __attribute__((format(printf, 4, 5)));
int Add(char* buf, int size, int n, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    const int m = vsnprintf(n < size ? buf + n : 0, n < size ? (size_t)(size - n) : 0, fmt, ap);
    va_end(ap);
    return m > 0 ? n + m : n;
}

/** A record's money and the totals the commit lines show. */
struct Summary {
    int money;
    unsigned int earned;
    int collected;                  ///< every location's cTotalCollected
    int stats;                      ///< the seven attribute points
};

Summary Summarize(const cBECharProfileDB* r)
{
    Summary s;
    s.money = r->mMoney;
    s.earned = r->mTotalMoneyEarned;
    s.collected = 0;
    for (int l = 0; l < 23; l++)
        s.collected += r->mCollectibles[l].cTotalCollected;
    const tBEStatDB& v = r->statDB;
    s.stats = v.cSpeed + v.cAccel + v.cTrick + v.cEdging + v.cSpin + v.cToughness + v.cStability;
    return s;
}

const char* Where()
{
    static char buf[kSaveFsPathMax];
    const char* d = getenv("SSX3_CAREER_DIR");
    snprintf(buf, sizeof buf, "%s", d && *d ? d : SaveFsRoot());
    return buf;
}

/** Profile @p p's records now, as a career (each +0x288 zeroed; round K18: the ridden record's account part in every
 *  record: one career per account), with the loaded ext and its draws brought up. */
void Current(int p, PcCtmCareer* c)
{
    memcpy(c->records, cBELibrary_profileLib[p], sizeof c->records);
    for (int r = 0; r < kPcCtmRecords; r++)
        memset(c->records[r] + kPcCtmBoltsMapAt, 0, 4);
    PcCtmAccountShare(c, sCfg.character[p]);
    memcpy(c->ext, Base(p).ext, sizeof c->ext);
    c->extSize = Base(p).extSize;
    char v[16];
    snprintf(v, sizeof v, "%u", DrawsOf(Base(p)) + sSim.draws[p]);
    if (!PcCtmExtSet(c, "reward_draws", v))
        HostLog("ctm", "profile %d: the ext is full: reward_draws not updated", p);
    if (!PcCtmItemsWonSet(c, sCfg.character[p], sSim.won[p]))
        HostLog("ctm", "profile %d: the ext is full: items_won not updated", p);
    PcCtmCareerHash(c);
}

/** A commit of profile @p p at segment tick @p tick (@p kind: PcCtmKind): the file (the writer), or its hash. */
void Commit(int p, int kind, int tick, const char* why)
{
    PcCtmCareer& c = *(PcCtmCareer*)Heap((void**)&sCfg.now, sizeof(PcCtmCareer));
    Current(p, &c);
    char base[65], hash[65];
    PcCtmHex(Base(p).hash, base);
    PcCtmHex(c.hash, hash);
    const int ch = sCfg.character[p];
    const Summary was = Summarize((const cBECharProfileDB*)Base(p).records[ch]);
    const Summary now = Summarize(&cBELibrary_profileLib[p][ch]);
    if (!sCfg.writer) {
        HostLog("ctm", "commit %u tick %d slot %d hash %s (%s; a client: the server's file decides, a desync alarm "
                "only); money $%d (%+d)", sSim.seq, tick, sCfg.slot[p], hash, why, now.money, now.money - was.money);
        return;
    }
    PcCtmCommitInfo info;
    memset(&info, 0, sizeof info);
    info.kind = kind;
    info.seq = sSim.seq;
    info.tick = tick;
    info.slot = sCfg.slot[p];
    info.character = ch;
    info.seed = sCfg.seed;
    memcpy(info.base, Base(p).hash, kPcCtmHashBytes);
    const unsigned int n = PcCtmFileBuild(&c, &info, sCfg.commit);   // (allocated at the load)
    char path[kSaveFsPathMax + 64];
    snprintf(path, sizeof path, "%s" SAVEFS_SEP "career-%03u-s%d.ssx3car", sCfg.out, sSim.seq, sCfg.slot[p]);
    const int ok = SaveFsMkdirs(sCfg.out) == 0 && SaveFsWriteAtomic(path, sCfg.commit, n) == 0;
    static const char* const kKind[] = {"career", "commit", "end"};
    if (!ok) {
        HostLog("ctm", "commit %u NOT WRITTEN: %s (%s): the segment's career stops here", sSim.seq, path,
                SaveFsError());
        return;
    }
    // the hub's line (round K4 reads it): the fields first, then the summary
    HostLog("ctm", "commit %u kind %s tick %d slot %d character %d base %s hash %s file %s (%s); money $%d (%+d), "
            "earned $%u (%+d), collectibles %d (%+d), attribute points %d (%+d), reward draws %u", sSim.seq,
            kKind[kind], tick, sCfg.slot[p], ch, base, hash, path, why, now.money, now.money - was.money, now.earned,
            (int)(now.earned - was.earned), now.collected, now.collected - was.collected, now.stats,
            now.stats - was.stats, DrawsOf(Base(p)) + sSim.draws[p]);
}

/**
 * Round ACLIVE: the career as it is now beside the commits, for what it earns in the ride (docs/online/HUB.md 98), when
 * something an achievement reads has changed: collectibles, challenges, places, feats, trophies. Not a commit: the count
 * of those is simulation state, this is the writer's own, and the hub never stores it as the career.
 */
struct Now {
    unsigned int print[kCareers];   ///< of what the career had when last looked at (0: not yet)
    int next;                       ///< the segment tick of the next look
} sNow;

enum { kNowTicks = 30 };            ///< between two looks

unsigned int NowPrint(const cBECharProfileDB* r)
{
    unsigned int h = 2166136261u;
    const struct { const void* p; unsigned int n; } part[] = {
        {r->mCollectibles, sizeof r->mCollectibles}, {r->mMissions, sizeof r->mMissions},
        {&r->mVisitLocFlags, sizeof r->mVisitLocFlags}, {r->mCareerHighlights, sizeof r->mCareerHighlights},
        {r->mAwardsReceived, sizeof r->mAwardsReceived}};
    for (const auto& a : part)
        for (unsigned int i = 0; i < a.n; i++)
            h = (h ^ ((const unsigned char*)a.p)[i]) * 16777619u;
    return h ? h : 1;
}

void NowWrite(int tick)
{
    if (tick < sNow.next)
        return;
    sNow.next = tick + kNowTicks;
    for (int p = 0; p < kCareers; p++) {
        if (sCfg.slot[p] < 0)
            continue;
        const unsigned int print = NowPrint(&cBELibrary_profileLib[p][sCfg.character[p]]);
        const unsigned int was = sNow.print[p];
        sNow.print[p] = print;
        if (!was || was == print || PcCtmWorldRiderParked(sCfg.slot[p]))
            continue;
        PcCtmCareer& c = *(PcCtmCareer*)Heap((void**)&sCfg.now, sizeof(PcCtmCareer));
        Current(p, &c);
        PcCtmCommitInfo info;
        memset(&info, 0, sizeof info);
        info.kind = kPcCtmKindCommit;
        info.seq = sSim.seq + 1;
        info.tick = tick;
        info.slot = sCfg.slot[p];
        info.character = sCfg.character[p];
        info.seed = sCfg.seed;
        memcpy(info.base, Base(p).hash, kPcCtmHashBytes);
        const unsigned int n = PcCtmFileBuild(&c, &info, sCfg.commit);
        char path[kSaveFsPathMax + 64];
        snprintf(path, sizeof path, "%s" SAVEFS_SEP "now-s%d.ssx3car", sCfg.out, sCfg.slot[p]);
        if (SaveFsMkdirs(sCfg.out) == 0 && SaveFsWriteAtomic(path, sCfg.commit, n) == 0)
            HostLog("feat", "career slot %d file %s", sCfg.slot[p], path);
    }
}

/** S20: a commit only at a live tick: the replay records (no playback or preview holds profile 0's words). */
int LiveTick(const cGame* game)
{
    return game && (!game->Replay || game->Replay->State == kGameRecording);
}

/**
 * Checks @p c's records against this disc's boot records in profile @p p (the copy just put in): each record's
 * character, its gear list's length and ids (cBECharProfileDB::buildBoltList's, from the disc's bolt database: the
 * kept bolt map indexes them). @return 1, or 0 with @p err set
 */
int FitsDisc(const PcCtmCareer* c, int p, char* err, int errSize)
{
    for (int r = 0; r < kPcCtmRecords; r++) {
        const cBECharProfileDB* rec = (const cBECharProfileDB*)c->records[r];
        const cBECharProfileDB* boot = &cBELibrary_profileLib[p][r];
        if (rec->mCharacterID != boot->mCharacterID || rec->mNumBolts != boot->mNumBolts) {
            snprintf(err, (size_t)errSize, "record %d: character %d with %d gear items, this disc's %d with %d", r,
                     rec->mCharacterID, rec->mNumBolts, boot->mCharacterID, boot->mNumBolts);
            return 0;
        }
        for (int b = 0; b < 525; b++)
            if (rec->mBolts[b].id != boot->mBolts[b].id) {
                snprintf(err, (size_t)errSize, "record %d: gear slot %d holds item %d, this disc's %d", r, b,
                         rec->mBolts[b].id, boot->mBolts[b].id);
                return 0;
            }
    }
    return 1;
}

/** Reads, checks and pins slot @p slot's career (hash @p want) into profile @p p. Stops the process on a failure. */
/**
 * Round K3: a re-run (SSX3_NET_REPLAY, the server's offline replay: tools/online/inputlog_check.py) takes its careers
 * from the input log itself (version 3's career lines), read here at the race's load: the server's replay opens its
 * log at the barrier, after the records are pinned. A log with no careers leaves SSX3_CAREER_DIR's files (a log of
 * version 2); a log that does not read leaves the pin to fail (the replay's own open then refuses it).
 */
void ReplayCareers(void)
{
    const char* path = getenv("SSX3_NET_REPLAY");
    if (!path || !*path)
        return;
    static PcInputLog sLog;     // (its arrays on the heap: PcInputLogFree)
    char err[200];
    if (!PcInputLogRead(path, &sLog, err, (int)sizeof err)) {
        HostLog("ctm", "the re-run's input log does not read (%s): no careers from it", err);
        return;
    }
    for (int i = 0; i < sLog.numCareers; i++)
        if (!PcCtmProvide(sLog.careerSlot[i], sLog.career[i], sLog.careerLen[i]))
            HostFatal("ctm", "the input log's career of slot %d (%d bytes) cannot be kept", sLog.careerSlot[i],
                      sLog.careerLen[i]);
    PcInputLogFree(&sLog);
}

void Pin(int p, int slot, int character, const unsigned char want[kPcCtmHashBytes])
{
    char hex[65], path[kSaveFsPathMax + 80], err[256];
    PcCtmHex(want, hex);
    snprintf(path, sizeof path, "%s" SAVEFS_SEP "%s.ssx3car", Where(), hex);
    unsigned char* data = 0;
    unsigned int n = 0;
    if (sFiles.givenSize[p]) {                  // round K3: a re-run's career, from its input log
        snprintf(path, sizeof path, "the input log's career of slot %d", slot);
        n = sFiles.givenSize[p];
        data = (unsigned char*)malloc(n);
        if (data)
            memcpy(data, sFiles.given[p], n);
    } else if (SaveFsReadAll(path, &data, &n) != 0) {
        HostFatal("ctm", "slot %d's career %.12s: no career file %s (%s): stopped, no other career may ride", slot,
                  hex, path, SaveFsError());
    }
    if (!data)
        HostFatal("ctm", "slot %d's career %.12s: out of memory: stopped", slot, hex);
    PcCtmCareer& c = sCfg.career[p];
    PcCtmCommitInfo info;
    const int ok = PcCtmFileParse(data, n, &c, &info, err, sizeof err);
    sFiles.pinnedSize[p] = 0;                   // round K3: kept for the input log (version 3)
    if (ok && n <= kPcCtmFileMax && Heap((void**)&sFiles.pinned[p], kPcCtmFileMax)) {
        memcpy(sFiles.pinned[p], data, n);
        sFiles.pinnedSize[p] = n;
    }
    free(data);
    if (!ok)
        HostFatal("ctm", "slot %d's career file %s: %s: stopped", slot, path, err);
    if (memcmp(c.hash, want, kPcCtmHashBytes))
        HostFatal("ctm", "slot %d: %s holds another career than the descriptor's %.12s: stopped", slot, path, hex);
    if (!PcCtmPinRecords(p, &c, err, sizeof err))
        HostFatal("ctm", "slot %d's career %.12s does not fit this disc's records (%s): stopped", slot, hex, err);
    const unsigned int draws = DrawsOf(c);
    sCfg.slot[p] = slot;
    sCfg.character[p] = character;
    sSim.won[p] = PcCtmItemsWon(&c, character);     // round K18b
    SeedStream(p, draws);
    const cBECharProfileDB* r = &cBELibrary_profileLib[p][character];
    const Summary s = Summarize(r);
    int shown = 0;
    for (int b = 0; b < r->mNumBolts && b < 525; b++)
        shown += (r->mBolts[b].flags & 4) != 0;
    HostLog("ctm", "slot %d rides career %s (%s, kind %d, ext %d bytes): profile %d's ten records pinned; character "
            "%d: money $%d, earned $%u, collectibles %d, attribute points %d, %d gear items shown, first time %d; the "
            "reward stream from the seed and %u draws", slot, hex, path, info.kind, c.extSize, p, character, s.money,
            s.earned, s.collected, s.stats, shown, r->bFirstTimeWorldCircuit, draws);
}

/** Builds the player's own profile save (cBESaveInterface::generateSaveProfile's bytes) for profile @p idx. */
/** A profile save's bytes (cBESaveInterface::generateSaveProfile's) from @p records (ten) and player row @p pl. */
void* ProfileSaveFrom(const unsigned char* records, const unsigned char* pl)
{
    unsigned char* b = (unsigned char*)Heap((void**)&sOwnSave, kProfileSaveBytes);
    memset(b, 0, kProfileSaveBytes);
    for (int i = 0; i < 12 && pl[i]; i++)           // (strncpy: the name, its NULs after)
        b[i] = pl[i];
    memcpy(b + 12, records, kProfileBytes);
    b[12 + kProfileBytes] = pl[0x11];               // cBEPlayerDB::cCharacterID, the profile's flag byte
    const int crc = MEM_crc16(b, kProfileSaveBytes - 4, kSaveSeed);
    memcpy(b + kProfileSaveBytes - 4, &crc, 4);
    return b;
}

void* OwnProfileSave(int idx)
{
    const unsigned char *profiles, *players, *scores;
    if (!PcRaceOwnTables(&profiles, &players, &scores) || idx < 0 || idx > 2)
        HostFatal("ctm", "a profile save (%d) in a career segment without the player's own tables: stopped (S14)",
                  idx);
    return ProfileSaveFrom(profiles + idx * kProfileBytes, players + idx * kPlayerBytes);
}

/** Builds the player's own options save (cBESaveInterface::generateSaveGame's bytes, the free bits 0). */
void* OwnGameSave()
{
    const unsigned char *profiles, *players, *scores;
    if (!PcRaceOwnTables(&profiles, &players, &scores))
        HostFatal("ctm", "an options save in a career segment without the player's own tables: stopped (S14)");
    unsigned char* b = (unsigned char*)Heap((void**)&sOwnSave, kProfileSaveBytes);
    memset(b, 0, kGameSaveBytes);
    memcpy(b, cBELibrary_optionDB, kOptionBytes);
    memcpy(b + kOptionBytes, scores, kHighScoreBytes);
    for (int i = 0; i < 6; i++) {
        const unsigned char* pl = players + i * kPlayerBytes;
        const unsigned int w = ((pl[0x10] >> 1) & 1u) | (unsigned int)pl[0x13] << 1;  // iUseDualShock, cControlMap
        memcpy(b + kOptionBytes + kHighScoreBytes + 4 * i, &w, 4);
    }
    const int crc = MEM_crc16(b, kGameSaveBytes - 4, kSaveSeed);
    memcpy(b + kGameSaveBytes - 4, &crc, 4);
    return b;
}

/**
 * SSX3_CTM_GUARD_TEST (a test, round K1): the game's own save calls in the segment, as its pause menu or lodge would
 * make them: the profile save (it must be the player's own profile 0, its checksum right), the options save (its
 * checksum), and a profile load (refused, profile 0's records unchanged). Logs one line each; "FAILED" on a fault.
 */
void Guards()
{
    cBESaveInterface* save = (cBESaveInterface*)cBE_getInterface_Fv(cBE_getBE(), kBESaveInterface);
    const unsigned char *profiles, *players, *scores;
    if (!save || !PcRaceOwnTables(&profiles, &players, &scores)) {
        HostLog("ctm", "SSX3_CTM_GUARD_TEST: FAILED: no save interface or own tables");
        return;
    }
    unsigned char* b = (unsigned char*)save->generateSaveProfile(0);
    int crc = 0;
    memcpy(&crc, b + kProfileSaveBytes - 4, 4);
    const int own = !memcmp(b + 12, profiles, kProfileBytes);
    const int sum = crc == MEM_crc16(b, kProfileSaveBytes - 4, kSaveSeed);
    const int career = !memcmp(b + 12, cBELibrary_profileLib[0], kProfileBytes);
    HostLog("ctm", "SSX3_CTM_GUARD_TEST: the profile save (S14): %s (the player's own records %s, the career's %s, "
            "checksum %s)", own && sum && !career ? "ok" : "FAILED", own ? "yes" : "no", career ? "YES" : "no",
            sum ? "right" : "WRONG");
    unsigned char* g = (unsigned char*)save->generateSaveGame();
    memcpy(&crc, g + kGameSaveBytes - 4, 4);
    HostLog("ctm", "SSX3_CTM_GUARD_TEST: the options save (S14): checksum %s",
            crc == MEM_crc16(g, kGameSaveBytes - 4, kSaveSeed) ? "right: ok" : "WRONG: FAILED");
    static unsigned char before[kProfileBytes];
    memcpy(before, cBELibrary_profileLib[0], kProfileBytes);
    memcpy(sOwnSave + 12, cBELibrary_profileLib[1], 64);    // (a load's bytes that differ, were it to run)
    const bool loaded = save->loadSaveProfile((char*)sOwnSave, 0);
    const int same = !memcmp(before, cBELibrary_profileLib[0], kProfileBytes);
    HostLog("ctm", "SSX3_CTM_GUARD_TEST: a profile load (S14): %s (returned %d, profile 0 %s)",
            !loaded && same ? "refused: ok" : "FAILED", (int)loaded, same ? "unchanged" : "CHANGED");
}

} // namespace

/**
 * Round K6 (the factored pin, also the shop job's and the client lodge's): career @p c's ten records into profile @p p,
 * each record's own bolt map pointer kept (the boot's: built from the same bolt list on every machine), each
 * record's visible flags restored as cBESaveInterface::loadSaveProfile does after its copy; refused (nothing copied)
 * when a record does not fit this disc's records in that profile (FitsDisc). @return 1, or 0 with @p err set
 */
extern "C" int PcCtmPinRecords(int p, const PcCtmCareer* c, char* err, int errSize)
{
    if (p < 0 || p > 2 || !FitsDisc(c, p, err, errSize))
        return 0;
    for (int r = 0; r < kPcCtmRecords; r++) {
        cBECharProfileDB* rec = &cBELibrary_profileLib[p][r];
        short* keep = rec->mpBoltsMap;
        memcpy(rec, c->records[r], kPcCtmRecordBytes);
        rec->mpBoltsMap = keep;
        rec->restoreVisibleFlags();
    }
    return 1;
}

extern "C" int PcCtmParseKey(const char* key, const char* a, PcCtmDesc* c)
{
    if (!strcmp(key, "career"))
        return sscanf(a, "%d", &c->on) == 1 && c->on >= 0 && c->on <= 2;   // (2: round K9's co-op world)
    if (!strcmp(key, "career_commit"))
        return sscanf(a, "%d", &c->commitTicks) == 1 && c->commitTicks >= kPcCtmCommitMin;
    if (!strcmp(key, "career_skip_station"))   // round K6: <cmd> <location> (the world scripts' UserSelect 3 or 4)
        return sscanf(a, "%d %d", &c->skipCmd, &c->skipLocation) == 2 && (c->skipCmd == 3 || c->skipCmd == 4)
               && c->skipLocation >= 0 && c->skipLocation < 23;
    if (!strcmp(key, "career_podium"))          // round COFLOW
        return sscanf(a, "%d", &c->podiumPair) == 1 && (c->podiumPair == 0 || c->podiumPair == 1);
    if (strcmp(key, "career_rec"))
        return -1;
    int slot, m = 0;
    if (sscanf(a, "%d %n", &slot, &m) != 1 || m <= 0 || slot < 0 || slot >= kPcCtmSlots)
        return 0;
    if (!PcCtmUnhex(a + m, c->rec[slot]))
        return 0;
    c->recSet |= 1u << slot;
    return 1;
}

extern "C" int PcCtmFormat(const PcCtmDesc* c, char* buf, int size, int n)
{
    if (!c->on)
        return n;
    n = Add(buf, size, n, "career %d\n", c->on);
    for (int i = 0; i < kPcCtmSlots; i++)
        if (c->recSet >> i & 1) {
            char hex[65];
            PcCtmHex(c->rec[i], hex);
            n = Add(buf, size, n, "career_rec %d %s\n", i, hex);
        }
    if (c->commitTicks)
        n = Add(buf, size, n, "career_commit %d\n", c->commitTicks);
    if (c->skipCmd)
        n = Add(buf, size, n, "career_skip_station %d %d\n", c->skipCmd, c->skipLocation);
    if (c->podiumPair)
        n = Add(buf, size, n, "career_podium 1\n");
    return n;
}

extern "C" int PcCtmCheck(const PcRaceDesc* d, char* err, int errSize)
{
    const PcCtmDesc& c = d->ctm;
    if (!c.on) {
        if (c.recSet || c.commitTicks) {
            snprintf(err, (size_t)errSize, "career_rec / career_commit without career 1");
            return 0;
        }
        return 1;
    }
    if (c.on == 2 && d->fr.on && (d->gamePath != 0 || d->humans != 2 || d->statsMax)) {
        snprintf(err, (size_t)errSize, "career 2: a co-op world segment of two humans (path 0, freeride 1, humans 2, "
                 "stats_max 0): path %d, freeride %d, humans %d, stats_max %d",
                 d->gamePath, d->fr.on, d->humans, d->statsMax);
        return 0;                               // round K9: the co-op world (pc/ctm/coop.cpp)
    }
    if (!d->fr.on && !PcCtmEventCheck(d, err, errSize))
        return 0;                               // round K3: an event segment; K11: a co-op one (pc/ctm/event.cpp)
    if (c.on == 1 && d->fr.on && (d->gamePath != 0 || d->humans != 1 || d->statsMax)) {
        snprintf(err, (size_t)errSize, "career 1: a world segment of one human so far (path 0, freeride 1, humans 1, "
                 "stats_max 0; co-op: round K9): path %d, freeride %d, humans %d, stats_max %d",
                 d->gamePath, d->fr.on, d->humans, d->statsMax);
        return 0;
    }
    for (int i = 0; i < kPcCtmSlots; i++) {
        const int human = i < d->humans;
        if (human != (int)(c.recSet >> i & 1)) {
            snprintf(err, (size_t)errSize, "career 1: slot %d %s", i, human ? "has no career_rec line"
                     : "has a career_rec line but no human");
            return 0;
        }
        if (human && (d->look[i][0] || d->ubers[i][0] || (d->slot[i].flags & 1) != i || d->slot[i].controller < 0
                      || d->slot[i].character < 0 || d->slot[i].character >= kPcCtmRecords)) {
            snprintf(err, (size_t)errSize, "career 1: slot %d takes its looks and uber tricks from its career (no "
                     "look / ubers lines), rides profile %d with a controller and a character", i, i);
            return 0;
        }
    }
    return 1;
}

extern "C" void PcCtmLoad(const PcRaceDesc* d)
{
    memset(&sSim, 0, sizeof sSim);
    memset(&sNow, 0, sizeof sNow);
    sCfg.on = 0;
    sCfg.ended = 0;
    sCfg.coop = 0;
    PcCtmWorldBegin(0, 0, -1);
    PcCtmCoopBegin(0);
    PcCtmMissionBegin(0);
    PcCtmEventBegin(0);
    PcCtmCoopHudBegin(d);                   // round K13: this process's segments (the partner's notices; coophud.cpp)
    sFiles.pinnedSize[0] = sFiles.pinnedSize[1] = 0;
    if (!d->ctm.on)
        return;
    sCfg.interval = d->ctm.commitTicks ? d->ctm.commitTicks : kPcCtmCommitDefault;
    sCfg.coop = d->ctm.on == 2;
    sCfg.seed = d->seed;
    sCfg.location = d->location;
    sCfg.start = d->fr.start;
    sCfg.skipCmd = d->ctm.skipCmd;
    sCfg.skipLocation = d->ctm.skipLocation;
    memset(&sDrop, 0, sizeof sDrop);
    const char* dm = getenv("SSX3_CTM_DROP_MS");        // round K4: the drop's grace (tests)
    sDrop.graceMs = dm && atoi(dm) > 0 ? atoi(dm) : d->fr.on ? kDropGraceMs : kDropGraceEventMs;
    const char* db = getenv("SSX3_CTM_DROP_BOT");
    sDrop.bot = db && atoi(db) > 0;
    sCfg.deferredLogged = 0;
    sCfg.randLogs = 0;
    sCfg.slot[0] = sCfg.slot[1] = -1;
    const char* out = getenv("SSX3_CAREER_OUT");
    snprintf(sCfg.out, sizeof sCfg.out, "%s", out && *out ? out : Where());
    sCfg.writer = !PcNetSessionOn() || PcNetIsServer();
    // a test (round K1): SSX3_CTM_AWARD_TEST="tick:award,..." gives the career's rider an award at those segment ticks
    // (cBERewardInterface::awardUser, as an event's end does: its random picks on the career's stream, S12); every
    // machine of a test sets the same, as a test's ride file. Round K15: award -1: rider 0's grudge
    // against rider 1
    const char* guard = getenv("SSX3_CTM_GUARD_TEST");  // a test (round K1): the save guards at that tick (Guards)
    sCfg.guardTick = guard && *guard ? (int)strtoul(guard, 0, 10) : -1;
    sCfg.awards = 0;
    for (const char* a = getenv("SSX3_CTM_AWARD_TEST"); a && *a && sCfg.awards < kAwardTests;) {
        int tick, award, used = 0;
        if (sscanf(a, "%d:%d%n", &tick, &award, &used) != 2 || used <= 0)
            break;
        sCfg.award[sCfg.awards][0] = tick;
        sCfg.award[sCfg.awards++][1] = award;
        a += used;
        a += *a == ',';
    }
    Heap((void**)&sCfg.career, kCareers * sizeof(PcCtmCareer));
    unsigned int key = 2166136261u ^ d->seed;   // round LODGE1: the same segment loaded again keeps its swaps
    for (int i = 0; i < kCareers * kPcCtmHashBytes; i++)
        key = (key ^ d->ctm.rec[i / kPcCtmHashBytes][i % kPcCtmHashBytes]) * 16777619u;
    if (key != sSwaps.key || !sCfg.coop) {
        for (int i = 0; i < kCareers; i++)
            for (int v = 0; v < sSwaps.n[i]; v++) {
                free(sSwaps.c[i][v]);
                sSwaps.c[i][v] = 0;
            }
        sSwaps.n[0] = sSwaps.n[1] = 0;
        sSwaps.key = key;
    }
    Heap((void**)&sCfg.commit, kPcCtmFileMax);
    ReplayCareers();
    for (int i = 0; i < d->humans && i < kCareers; i++)
        Pin(i, i, d->slot[i].character, d->ctm.rec[i]);
    sSim.on = 1;
    sSim.cur = -1;
    sSim.nextCommit = d->fr.on ? sCfg.interval : 0x7FFFFFFF;    // (round K3: an event commits at its end only)
    sSim.startAi = -1;
    sSim.last = -1;
    sCfg.on = 1;
    for (int i = 0; i < kCareers; i++) {
        sFiles.givenSize[i] = 0;                // (a re-run's careers serve one load)
    }
    if (d->fr.on)
        HostLog("ctm", "career segment: %d career(s)%s, a commit every %d ticks and at the end; %s", d->humans,
                sCfg.coop ? " (co-op: shared credit)" : "", sCfg.interval, sCfg.writer
                ? "this process writes the commit files" : "a client: commit hashes only");
    else
        HostLog("ctm", "career segment: %d career(s), a commit at the event's end; %s", d->humans,
                sCfg.writer ? "this process writes the commit files" : "a client: commit hashes only");
    PcCtmWorldBegin(d->fr.on, d->humans, d->location);  // round K2: the world segment's career parts (world.cpp)
    PcCtmCoopBegin(sCfg.coop);                          // round K9: the co-op world's shared credit (coop.cpp)
    PcCtmMissionBegin(sCfg.coop && d->fr.on);           // round K10: co-op Big Challenges (coopmission.cpp)
    PcCtmEventBegin(d);                                 // round K3: an event segment's heats and end (event.cpp)
}

extern "C" int PcCtmOn(void)
{
    return sCfg.on;
}

extern "C" int PcCtmCoop(void)
{
    return sCfg.on && sCfg.coop;
}

extern "C" int PcCtmCareerSlot(int p)
{
    return sCfg.on && p >= 0 && p < kCareers ? sCfg.slot[p] : -1;
}

extern "C" int PcCtmCareerCharacter(int p)
{
    return sCfg.on && p >= 0 && p < kCareers && sCfg.slot[p] >= 0 ? sCfg.character[p] : -1;
}

extern "C" void PcCtmTickEnd(struct cGame* game)
{
    PcCtmEventDiag(game);                       // round K3: SSX3_CTM_EVENT_LOG (a test's log, offline careers too)
    if (!sCfg.on || sCfg.ended)
        return;
    if (sCfg.coop && game && game->AI && PcRaceTick() < 0)
        PcCtmPartnerPlace(game, 0);             // round K16: the opening is over for the host: the partner beside it
    if (!game || !game->AI || PcRaceTick() < 0)
        return;                                 // (from the barrier on: the race layer's first shared tick)
    if (sSim.startAi < 0 && sCfg.coop)
        PcCtmPartnerStart(sCfg.location);       // round K15: the partner's record at the start, as the host's
    if (sSim.startAi < 0 && sCfg.coop)
        PcCtmPartnerPlace(game, 1);             // round K16: ... and the partner beside the host
    if (sSim.startAi < 0)
        sSim.startAi = game->AI->AITick;        // (the game's clock, rolled back with the game: the event timer does
    int tick = game->AI->AITick - sSim.startAi; // not run in a free ride)
    if (PcCtmEventOn())
        tick = PcRaceTick();                    // round K3: an event's heats restart the AI's clock; race ticks run on
    sSim.last = tick;
    PcCtmWorldTickEnd(game);                    // round K2: the rider's location start, as offline (world.cpp)
    PcCtmEventTickEnd(game);                    // round K3: an event segment's heat ends (event.cpp)
    PcCtmCoopTickEnd(game);                     // round K9: the co-op world's flake log (coop.cpp; a test's)
    PcCtmMissionTickEnd(game);                  // round K10: the banks' offers and fails (coopmission.cpp)
    if (tick == sCfg.guardTick && !PcRollbackResimulating())
        Guards();
    for (int i = 0; i < sCfg.awards; i++)
        if (sCfg.award[i][0] == tick && sCfg.slot[0] >= 0 && sCfg.award[i][1] == -1) {
            if (!PcRollbackResimulating())
                HostLog("ctm", "SSX3_CTM_AWARD_TEST: rider 1 knocks rider 0 down four times at segment tick %d (a test "
                        "of the grudge message, an evening's bumps)", tick);
            for (int k = 0; k < 4; k++)             // (round K15: 24 points: the message is sure to come)
                cBEAggressionInterface_applyAggression(cBEAggressionInterface_getThis(), 0, 1, kAGG_BERTUZZI);
        } else if (sCfg.award[i][0] == tick && sCfg.slot[0] >= 0) {
            if (!PcRollbackResimulating())
                HostLog("ctm", "SSX3_CTM_AWARD_TEST: award %d to slot %d's character %d at segment tick %d (a test)",
                        sCfg.award[i][1], sCfg.slot[0], sCfg.character[0], tick);
            cBERewardInterface_awardUser(cBE_getInterface_Fv(cBE_getBE(), kBERewardInterface), 0, sCfg.character[0],
                                         sCfg.award[i][1]);
        }
    if (sCfg.writer && PcNetSessionOn() && PcCtmWorldOn() && LiveTick(game) && !PcRollbackResimulating())
        NowWrite(tick);
    if (tick < sSim.nextCommit)
        return;
    if (!LiveTick(game)) {                      // S20: deferred to the next live tick
        if (tick >= sSim.nextCommit + kDeferLog && !sCfg.deferredLogged && !PcRollbackResimulating()) {
            sCfg.deferredLogged = 1;
            HostLog("ctm", "commit %u deferred since segment tick %d: the replay is not recording (state %d)",
                    sSim.seq + 1, sSim.nextCommit, game && game->Replay ? game->Replay->State : -1);
        }
        return;
    }
    sSim.seq++;
    sSim.nextCommit = (tick / sCfg.interval + 1) * sCfg.interval;
    if (PcRollbackResimulating())
        return;                                 // (decided again, written once: the first run's)
    for (int p = 0; p < kCareers; p++)
        if (sCfg.slot[p] >= 0 && PcCtmWorldCommitsRider(sCfg.slot[p], sSim.seq))   // (round K12: not a parked one's)
            Commit(p, kPcCtmKindCommit, tick, PcCtmWorldRiderParked(sCfg.slot[p]) ? "the park" : "the interval");
}

extern "C" void PcCtmSegmentEnd(const char* why)
{
    if (!sCfg.on || sCfg.ended)
        return;
    sCfg.ended = 1;
    if (sCfg.coop && PcCtmEventOn() && PcNetSessionOn() && PcNetIsServer()) {
        int lost = 0;                           // round CTMDROP1: the hub's line: who does not load the next segment
        for (int k = 0; k < kCareers; k++)
            if (sCfg.slot[k] >= 0 && PcNetServerSlotLost(sCfg.slot[k], kLostMs))
                lost |= 1 << sCfg.slot[k];
        if (lost)
            HostLog("ctm", "gone at the end: slots %d (their riders finished on the bot)", lost);
    }
    sSim.seq++;
    PcCtmCoopHudEnd();                          // round K15: a co-op event's end kept for the results (coophud.cpp)
    PcCtmEventEnd();                            // round K3: an event segment's outcome (event.cpp; logged)
    why = PcCtmEventWhy(why);
    for (int p = 0; p < kCareers; p++)
        if (sCfg.slot[p] >= 0 && PcCtmWorldCommitsRider(sCfg.slot[p], sSim.seq))   // (round K12: not a parked one's)
            Commit(p, kPcCtmKindEnd, sSim.last, why);
    sCfg.on = 0;
    sSim.on = 0;
}

extern "C" void PcCtmRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(size_t)&sSim;
    *hi = sCfg.on ? *lo + (unsigned int)sizeof sSim : *lo;
}

extern "C" unsigned int PcCtmSimHash(void)
{
    if (!sCfg.on)
        return 0;
    unsigned int h = 2166136261u;
    for (int p = 0; p < kCareers; p++) {
        if (sCfg.slot[p] < 0)
            continue;
        const unsigned char* r = (const unsigned char*)&cBELibrary_profileLib[p][sCfg.character[p]];
        for (int i = 0; i < kPcCtmRecordBytes; i++)
            if (i < kPcCtmBoltsMapAt || i >= kPcCtmBoltsMapAt + 4)
                h = (h ^ r[i]) * 16777619u;
        for (int k = 0; k < 6; k++)
            h = (h ^ sSim.stream[p][k]) * 16777619u;
        h = (h ^ sSim.draws[p]) * 16777619u;
        h = (h ^ sSim.won[p]) * 16777619u;      // round K18b
        if (sSim.ver[p])
            h = (h ^ (unsigned int)sSim.ver[p]) * 16777619u;    // round LODGE1
    }
    h = PcCtmWorldHash(h);                      // round K2: the world segment's location, pools, boundary
    h = PcCtmCoopHash(h);                       // round K9: the co-op world's award banks, the riders' places
    h = PcCtmMissionHash(h);                    // round K10: the co-op Big Challenges' banks and offers
    h = PcCtmEventHash(h);                      // round K3: an event segment's heats
    h = (h ^ sSim.seq) * 16777619u;
    h = (h ^ (unsigned int)sSim.nextCommit) * 16777619u;
    h = (h ^ (unsigned int)sSim.startAi) * 16777619u;
    return h | 1u;
}

extern "C" int PcCtmSwapGive(int p, int ver, const unsigned char* data, unsigned int size, char* err, int errSize)
{
    err[0] = 0;
    if (!PcCtmCoop() || p < 0 || p >= kCareers || sCfg.slot[p] < 0 || ver < 1 || ver > kPcCtmSwaps) {
        snprintf(err, (size_t)errSize, "no such career here (%d, visit %d)", p, ver);
        return 0;
    }
    if (ver > sSwaps.n[p] + 1) {
        snprintf(err, (size_t)errSize, "visit %d after visit %d", ver, sSwaps.n[p]);
        return 0;
    }
    PcCtmCareer* c = (PcCtmCareer*)malloc(sizeof(PcCtmCareer));
    PcCtmCommitInfo info;
    if (!c) {
        snprintf(err, (size_t)errSize, "out of memory");
        return 0;
    }
    if (!PcCtmFileParse(data, size, c, &info, err, errSize) || !FitsDisc(c, p, err, errSize)) {
        free(c);
        return 0;
    }
    if (ver <= sSwaps.n[p]) {                   // (told again: the same one)
        const int same = !memcmp(c->hash, sSwaps.c[p][ver - 1]->hash, kPcCtmHashBytes);
        free(c);
        if (!same)
            snprintf(err, (size_t)errSize, "another career for visit %d", ver);
        return same;
    }
    sSwaps.c[p][sSwaps.n[p]++] = c;
    char hex[65];
    PcCtmHex(c->hash, hex);
    HostLog("ctm", "co-op: rider %d's career from its lodge, visit %d: %.12s (%u bytes)", p, ver, hex, size);
    return 1;
}

extern "C" unsigned int PcCtmCommitsNow(void)
{
    return sSim.seq;
}

extern "C" int PcCtmSwapCount(int p)
{
    return p >= 0 && p < kCareers ? sSwaps.n[p] : 0;
}

extern "C" int PcCtmSwapNow(int p)
{
    return PcCtmCoop() && p >= 0 && p < kCareers ? sSim.ver[p] : 0;
}

extern "C" unsigned int PcCtmSwapFile(int p, int ver, unsigned char out[kPcCtmFileMax])
{
    return p >= 0 && p < kCareers && ver >= 1 && ver <= sSwaps.n[p] ? PcCtmFileBuild(sSwaps.c[p][ver - 1], 0, out) : 0;
}

extern "C" const struct PcCtmCareer* PcCtmSwapCareer(int p, int ver)
{
    if (p < 0 || p >= kCareers || ver < 0 || ver > sSwaps.n[p])
        return 0;
    return ver ? sSwaps.c[p][ver - 1] : &sCfg.career[p];
}

extern "C" unsigned int PcCtmSwapApply(int p, int ver)
{
    if (!PcCtmCoop() || p < 0 || p >= kCareers || ver <= sSim.ver[p])
        return 0;
    if (ver > sSwaps.n[p]) {                    // (the server waits for both games: a fault: the hashes stop it)
        HostLog("ctm", "co-op: rider %d's career of visit %d is not here: it rides on as it was", p, ver);
        return 0;
    }
    const PcCtmCareer& c = *sSwaps.c[p][ver - 1];
    char err[160];
    if (!PcCtmPinRecords(p, &c, err, sizeof err)) {
        HostLog("ctm", "co-op: rider %d's career of visit %d does not fit (%s): it rides on as it was", p, ver, err);
        return 0;
    }
    sSim.ver[p] = ver;
    sSim.draws[p] = 0;
    sSim.won[p] = PcCtmItemsWon(&c, sCfg.character[p]);
    SeedStream(p, DrawsOf(c));
    PcRaceProfileTables(p);                     // the attributes and the uber tricks the race reads (pc/net/race.cpp)
    return 1;
}

/** The server: SSX3_CTL's "career SLOT HASH" lines (the hub's, before a rider comes back from its lodge). */
static void SwapsFromHub()
{
    int slot;
    char hex[65], path[kSaveFsPathMax + 80], err[200] = "";
    while (HostCtlCareer(sCtlSeen, &slot, hex)) {
        sCtlSeen++;
        const int p = slot == sCfg.slot[0] ? 0 : slot == sCfg.slot[1] ? 1 : -1;
        unsigned char want[kPcCtmHashBytes], *data = 0;
        unsigned int n = 0;
        int ok = PcCtmCoop() && p >= 0 && PcCtmWorldRiderParked(p) == kPcCtmParkLodge && PcCtmUnhex(hex, want);
        if (!ok)
            snprintf(err, sizeof err, "its rider is not in a lodge");
        snprintf(path, sizeof path, "%s" SAVEFS_SEP "%s.ssx3car", Where(), hex);
        if (ok && SaveFsReadAll(path, &data, &n) != 0) {
            snprintf(err, sizeof err, "no file %s", path);
            ok = 0;
        }
        const int ver = p >= 0 ? sSwaps.n[p] + 1 : 0;
        ok = ok && PcCtmSwapGive(p, ver, data, n, err, sizeof err);
        if (ok && memcmp(sSwaps.c[p][ver - 1]->hash, want, kPcCtmHashBytes)) {
            free(sSwaps.c[p][--sSwaps.n[p]]);
            snprintf(err, sizeof err, "the file holds another career");
            ok = 0;
        }
        free(data);
        HostLog("ctm", "co-op: slot %d's career from the hub %.12s: %s%s", slot, hex, ok ? "taken" : "refused: ", err);
        if (ok)
            PcSnapGiveCareer(p, ver);           // to both games (pc/net/snapjoin.cpp)
        else if (p >= 0)
            PcSnapGiveFailed(sCfg.slot[p]);     // (its return is the regroup: the career is the hub's, whole)
    }
}

extern "C" int PcCtmCareerFile(int slot, const unsigned char** data)
{
    for (int p = 0; p < kCareers; p++)
        if (sCfg.slot[p] == slot && sFiles.pinnedSize[p]) {  // (after the end too: the log at the session's end)
            *data = sFiles.pinned[p];
            return (int)sFiles.pinnedSize[p];
        }
    *data = 0;
    return 0;
}

extern "C" int PcCtmProvide(int slot, const unsigned char* data, int size)
{
    if (slot < 0 || slot >= kCareers || size <= 0 || size > kPcCtmFileMax || !data
        || !Heap((void**)&sFiles.given[slot], kPcCtmFileMax))
        return 0;
    memcpy(sFiles.given[slot], data, (size_t)size);
    sFiles.givenSize[slot] = (unsigned int)size;
    HostLog("ctm", "slot %d's career: %d bytes given (a re-run's input log; round K5: the hub's download), in place "
            "of SSX3_CAREER_DIR's file", slot, size);
    return 1;
}

/**
 * career_rand (cBERewardInterface's random picks; pc_hook.h): with @p on 1 profile @p profile's career stream stands
 * in for BXrandom, with 0 it is taken back (S12). Nothing outside a career segment, or for a profile with no career
 * (a computer's: the rewards go to humans only; logged).
 */
extern "C" void PcHook_career_rand(int profile, int on)
{
    if (!sCfg.on || !sSim.on)
        return;
    if (on) {
        if (sSim.depth++)
            return;
        sSim.cur = profile >= 0 && profile < kCareers && sCfg.slot[profile] >= 0 ? profile : -1;
        if (sSim.cur < 0) {
            if (!PcRollbackResimulating())
                HostLog("ctm", "a reward draw for profile %d, which rides no career: BXrand as offline", profile);
            return;
        }
        memcpy(sSim.saved, BXrandom, sizeof sSim.saved);
        memcpy(BXrandom, sSim.stream[sSim.cur], sizeof sSim.saved);
        return;
    }
    if (sSim.depth <= 0 || --sSim.depth > 0)
        return;
    if (sSim.cur < 0)
        return;
    const int drew = memcmp(sSim.stream[sSim.cur], BXrandom, sizeof sSim.saved) != 0;   // (round K15: a message's hook
    memcpy(sSim.stream[sSim.cur], BXrandom, sizeof sSim.saved);                         // may draw nothing)
    memcpy(BXrandom, sSim.saved, sizeof sSim.saved);
    if (!drew) {
        sSim.cur = -1;
        return;
    }
    sSim.draws[sSim.cur]++;
    if (!PcRollbackResimulating() && ++sCfg.randLogs <= 20)
        HostLog("ctm", "a reward draw for profile %d on its career's stream (%u this segment, segment tick %d)",
                sSim.cur, sSim.draws[sSim.cur], sSim.last);
    sSim.cur = -1;
}

/**
 * Round K18b, career_medal_item (cBERewardInterface::calculateUserTrackMedalRewards, before the game gives an event's
 * first gold or platinum its item; pc_hook.h). The medals are the account's, the gear that can only be won the
 * rider's: each rider wins it by winning the event's medal itself. The game gives it once a record (golds 0; a rival
 * event's or a peak run's category once at all), so for a rider with its own first gold here and the medal the
 * account's already, the category counts as not given and the game's own awardUser gives it: the pick among this
 * rider's items not owned (career_rand's stream, as a first win's), the awards' list, the gear. The rest of the event
 * is the game's: half cash, no second medal. A rider's later golds here give nothing (its bit in the ridden rider's
 * mask, simulation state).
 */
extern "C" void PcHook_career_medal_item(int profile, int character, int mode, int location, int award, int golds)
{
    if (!sCfg.on || !sSim.on || profile < 0 || profile >= kCareers || sCfg.slot[profile] < 0
        || character != sCfg.character[profile])
        return;
    const int type = cBELibrary_getScoreType(location, mode);
    if (type < 0 || type >= kNumScoreTypes || (sSim.won[profile] >> type & 1))
        return;
    sSim.won[profile] |= 1u << type;
    if (!golds)
        return;                                 // (the account's first: the game gives it next)
    cBECharProfileDB& r = cBELibrary_profileLib[profile][character];
    if (award >= 0 && award < 32)
        r.mAwardsReceived[award / 8] &= (unsigned char)~(1 << (award % 8));
    if (!PcRollbackResimulating())
        HostLog("ctm", "profile %d: character %d's first gold in event %d at location %d, a medal the account has: its "
                "own item (award %d)", profile, character, mode, location, award);
    cBERewardInterface_awardUser(cBE_getInterface_Fv(cBE_getBE(), kBERewardInterface), profile, character, award);
}

/**
 * career_save (cBESaveInterface::generateSaveProfile / generateSaveGame; pc_hook.h): in a career segment the card gets
 * the player's own tables as they were before the segment (the race layer's copy), built in a host buffer: no game
 * heap block, no interface discard (S14), and never the online career.
 */
extern "C" int PcHook_career_save(int profile, void** out)
{
    const unsigned char *recs, *pl;
    if (!sCfg.on && profile == 0 && PcHubScratchOwn(&recs, &pl)) {
        // round K7: the lodge or an online Customize (Rider Details' Options can offer a save): profile 0 holds a
        // scratch copy of the online career; the card gets the player's own, as put aside
        *out = ProfileSaveFrom(recs, pl);
        HostLog("ctm", "the game's profile save during the lodge or an online Customize: the player's own profile 0, "
                "as put aside (the online career never reaches the card)");
        return 1;
    }
    if (!sCfg.on)
        return 0;
    *out = profile < 0 ? OwnGameSave() : OwnProfileSave(profile);
    HostLog("ctm", "the game's %s save in a career segment: the player's own tables (S14: no save code runs, the "
            "online career never reaches the card)", profile < 0 ? "options" : "profile");
    return 1;
}

/** career_load (cBESaveInterface::loadSaveProfile / loadSaveGame): refused in a career segment (S14). */
extern "C" int PcHook_career_load(int profile)
{
    if (!sCfg.on)
        return 0;
    HostLog("ctm", "a save's load (profile %d) refused in a career segment (S14: the career's records stay pinned)",
            profile);
    return 1;
}

/** career_preview (cWScriptMan::previewLocalMission): refused in a career segment (S21: a world rewind). */
extern "C" int PcHook_career_preview(int mission)
{
    if (!sCfg.on)
        return 0;
    HostLog("ctm", "Big Challenge %d's preview refused in a career segment (S21: it rewinds the world)", mission);
    return 1;
}

// ---- round K4: the drop, an event's Quit, the hub's end, Transport's check, the new career -------------------------

namespace {

/** The segment ends now, between ticks (the server; no tick runs any more): its boundary, the end commit, the exit.
 *  @param arg an event's argument in the hub's line (round K15: a drop's absent slots, a bit each) */
void EndNow(int kind, const char* what, int arg = 0)
{
    sDrop.done = 1;
    if (PcCtmWorldOn()) {
        PcCtmWorldEndNow(kind);             // (world.cpp: the boundary's line and the end commit, the session over)
        return;
    }
    static const char* const kName[] = {"none", "event", "station", "pause", "quit", "transport", "drop", "hub"};
    char why[160];
    snprintf(why, sizeof why, "boundary: %s in the event at location %d", what, sCfg.location);
    const int ai = SSXApp && SSXApp->Game && SSXApp->Game->AI ? SSXApp->Game->AI->AITick : -1;
    // the hub's line (as world.cpp's): the kind, its argument, the location, the ticks
    HostLog("ctm", "boundary %s arg %d location %d ai_tick %d race_tick %d", kind >= 0 && kind <= kPcCtmBoundaryHub
            ? kName[kind] : "none", arg, sCfg.location, ai, PcRaceTick());
    PcCtmSegmentEnd(why);                   // (an event's reason: event.cpp's "a quit in heat N")
    PcRaceSessionOver(why);
}


/**
 * Round CTMDROP1, a co-op career's drop (CTM3_TECH.md 5.6), the server: the segment runs on for whoever is there. The
 * bot rides an absent player's rider (session.cpp), a world's parks it after some three seconds (world.cpp AwayTick)
 * and has it ride on beside the partner once its player is back. Only with nobody there (absent, or in the lodge) does
 * the segment hold, for the drop's grace; past it the segment commits and ends. A new process in the slot cannot catch
 * a world up (its frames' window is trimmed): the regroup. @return nonzero while the segment holds
 */
int CoopDropHold(unsigned long long now)
{
    const bool world = PcCtmWorldOn();
    int absent = 0, here = 0;
    for (int k = 0; k < 2; k++) {
        const int slot = sCfg.slot[k];
        if (slot < 0)
            continue;
        const int st = PcNetServerSlotState(slot), parked = PcCtmWorldRiderParked(k);
        const int join = parked ? PcSnapJoinServerState(slot) : 0;
        if (world && !PcCtmWorldBoundaryPending()
            && (join == kPcSnapJoinFailed || (!join && parked != kPcCtmParkLodge && PcNetServerSlotFresh(slot)))) {
            EndNow(kPcCtmBoundaryRegroup, join ? "the regroup (the snapshot join failed)"
                   : "the regroup (a rider back in a new process)");
            return 1;
        }
        if (world && !PcCtmWorldBoundaryPending() && parked != kPcCtmParkLodge && PcNetServerSlotApart(slot)) {
            EndNow(kPcCtmBoundaryRegroup, "the regroup (a rider's game went apart twice)");
            return 1;
        }
        if (join == kPcSnapJoinRestored && !st && PcSnapGivesHeld())
            PcCtmWorldUnparkLater(slot);    // round K12b: joined and caught up: it rides again
        if (join || parked == kPcCtmParkLodge)
            continue;
        if ((st & 1) && !PcNetServerSlotHasInput(slot, PcRaceTick() + 1))
            absent |= 1 << slot;
        else
            here |= 1 << slot;              // (there, or its inputs sent before it left run first, as solo)
    }
    if (here || !absent) {
        if (sDrop.since)
            HostLog("ctm", "co-op: back after %.1f s: the segment runs on after race tick %d",
                    (now - sDrop.since) / 1e9, PcRaceTick());
        sDrop.since = 0;
        return 0;
    }
    if (!sDrop.since) {
        sDrop.since = now;
        HostLog("ctm", "co-op: nobody is there after race tick %d (absent slots %d): the segment holds (the drop in %d "
                "ms)", PcRaceTick(), absent, sDrop.graceMs);
    }
    if (now - sDrop.since < (unsigned long long)sDrop.graceMs * 1000000ull)
        return 1;
    HostLog("ctm", "co-op: nobody came back: the segment commits at race tick %d and ends (the drop)", PcRaceTick());
    EndNow(kPcCtmBoundaryDrop, "the riders dropped", absent);
    return 1;
}

} // namespace

extern "C" int PcCtmHoldsAbsent(const PcRaceDesc* d)
{
    const char* b = getenv("SSX3_CTM_DROP_BOT");
    return d && d->ctm.on == 1 && !(b && atoi(b) > 0);  // (round CTMDROP1: co-op: the partner rides on)
}

extern "C" int PcCtmDropHold(void)
{
    if (!sCfg.on || sCfg.ended || sDrop.done || !PcNetSessionOn() || !PcNetIsServer())
        return 0;
    if (PcCtmEventOn()) {                   // an event segment's commands (a world segment's: world.cpp's Traffic)
        int slot, kind, arg, seq, tick;
        while (PcNetCareerTake(&slot, &kind, &arg, &seq, &tick))
            if (kind == kPcCtmCmdQuit) {
                HostLog("ctm", "slot %d's Quit (seq %d) at race tick %d: the event segment ends", slot, seq,
                        PcRaceTick());
                EndNow(kPcCtmBoundaryQuit, "the player's Quit", sCfg.coop ? slot : 0);   // (round COCHAL: who leaves)
                return 1;
            }
        const int cut = PcCtmEventCutAsked();       // round COCHAL: both riders' End Event, a peak run's restart
        if (cut) {
            EndNow(kPcCtmBoundaryQuit, cut == kPcCtmVoteEnd ? "the riders' End Event" : "the riders' Restart Event",
                   cut == kPcCtmVoteEnd ? kPcCtmQuitVoteEnd : kPcCtmQuitVoteRestart);
            return 1;
        }
    }
    SwapsFromHub();
    if (gHostCtlEnd && PcRaceTick() >= 0) { // the hub's end (netgame.cpp's ServerHostEnd leaves it here; before the
                                            // first tick: the hub's exit after its grace, no commit)
        HostLog("ctm", "the hub's end (SSX3_CTL) at race tick %d: the segment commits and ends", PcRaceTick());
        EndNow(kPcCtmBoundaryHub, "the hub's end");
        return 1;
    }
    if (gHostCtlRegroup && PcRaceTick() >= 0 && PcCtmWorldOn() && !PcCtmWorldBoundaryPending()) {
        if (!sDrop.regroupNs) {             // round K12: the hub's regroup (a rider back, a friend's drop-in)
            sDrop.regroupNs = HostMonotonicNs();
            HostLog("ctm", "the hub's regroup (SSX3_CTL) at race tick %d", PcRaceTick());
        }
        if (PcCtmWorldRegroupReady(sDrop.regroupNs)) {
            HostLog("ctm", "the regroup: the segment commits at race tick %d and ends", PcRaceTick());
            EndNow(kPcCtmBoundaryRegroup, "the regroup");
            return 1;
        }
    }
    if (sDrop.bot || PcRaceTick() < 0 || PcCtmWorldBoundaryPending())
        return 0;                           // (a Quit or a Transport asked: its tick's end ends the segment)
    if (sCfg.coop)
        return CoopDropHold(HostMonotonicNs());
    const int who = sCfg.slot[0], st = PcNetServerSlotState(who);
    const unsigned long long now = HostMonotonicNs();
    if (st == 1 && !sDrop.since && PcNetServerSlotHasInput(who, PcRaceTick() + 1))
        return 0;                           // its inputs sent before it left run first (a boundary they ride into,
                                            // a station's, ends the segment as it ended the client's)
    if (!st) {
        if (sDrop.since)
            HostLog("ctm", "slot %d is back after %.1f s: the world runs on after race tick %d", who,
                    (now - sDrop.since) / 1e9, PcRaceTick());
        sDrop.since = 0;
        return 0;
    }
    if (!sDrop.since) {
        sDrop.since = now;
        HostLog("ctm", "slot %d is %s after race tick %d: the world holds (no bot rides a career; the drop in %d ms)",
                who, st & 2 ? "on the server's bot" : "absent", PcRaceTick(), sDrop.graceMs);
    }
    if ((st & 2) || now - sDrop.since >= (unsigned long long)sDrop.graceMs * 1000000ull) {
        HostLog("ctm", "slot %d %s: the segment commits at race tick %d and ends (the solo drop: CTM3_TECH.md 5.6)",
                who, st & 2 ? "is on the server's bot" : "did not come back", PcRaceTick());
        EndNow(kPcCtmBoundaryDrop, "the rider dropped", 1 << who);
    }
    return 1;
}

extern "C" unsigned int PcCtmCommitNow(void)
{
    if (!sCfg.on || sCfg.ended)
        return 0;
    sSim.nextCommit = sSim.last;                // (PcCtmTickEnd's commit test follows the world's tick end)
    return sSim.seq + 1;
}

extern "C" int PcCtmStartPoint(void)
{
    return sCfg.on ? sCfg.start : -1;
}

extern "C" int PcCtmStationSkip(int rider, int cmd, int location)
{
    if (!sCfg.on || !sCfg.skipCmd || cmd != sCfg.skipCmd || location != sCfg.skipLocation
        || (sSim.stationSkipped >> rider & 1)
        || PcRaceTick() >= kPcCtmStationSkipTicks)
        return 0;
    sSim.stationSkipped |= 1 << rider;
    if (!PcRollbackResimulating())
        HostLog("ctm", "race tick %d: the station (UserSelect %d) at location %d passes: rider %d rode on from its "
                "menu (career_skip_station)", PcRaceTick(), cmd, location, rider);
    return 1;
}

extern "C" int PcCtmDropHolds(void)
{
    return sCfg.on && !sCfg.ended && !sDrop.done && sDrop.since && PcNetSessionOn() && PcNetIsServer()
           && !PcRollbackResimulating();
}

extern "C" int PcCtmTravelOk(int location, char* why, int size)
{
    if (location < 0 || location >= kTravelLocations) {
        snprintf(why, (size_t)size, "no such location");
        return 0;
    }
    if (!sCfg.on || sCfg.slot[0] < 0) {
        snprintf(why, (size_t)size, "no career pinned");
        return 0;
    }
    const cBECharProfileDB& r = cBELibrary_profileLib[0][sCfg.character[0]];
    const int peak = cBELibrary_locationDB[location].segmentID;
    if ((peak == 1 && r.bPeak2Locked) || (peak == 2 && r.bPeak3Locked)) {
        snprintf(why, (size_t)size, "Peak %d is locked for this rider", peak + 1);
        return 0;
    }
    return 1;
}

extern "C" void PcCtmBootJob(const unsigned char* profile0)
{
    const char* out = getenv("SSX3_CTM_NEW_CAREER");
    if (!out || !*out || !profile0)
        return;
    PcCtmCareer& c = *(PcCtmCareer*)Heap((void**)&sCfg.now, sizeof(PcCtmCareer));
    memset(&c, 0, sizeof c);
    memcpy(c.records, profile0, sizeof c.records);
    for (int r = 0; r < kPcCtmRecords; r++)
        memset(c.records[r] + kPcCtmBoltsMapAt, 0, 4);
    PcCtmAccountShare(&c, 0);                   // round K18 (the game's init gives all ten the same: nothing changes)
    PcCtmCareerHash(&c);
    unsigned char* file = (unsigned char*)Heap((void**)&sCfg.commit, kPcCtmFileMax);
    const unsigned int n = PcCtmFileBuild(&c, 0, file);
    const int ok = SaveFsWriteAtomic(out, file, n) == 0;
    char hash[65];
    PcCtmHex(c.hash, hash);
    HostLog("ctm", "new career %s file %s (%s; the boot's profile 0: the game's own init and starting gear)", hash, out,
            ok ? "written" : SaveFsError());
    // the completion's denominators, from the game's tables (the hub's summary: CTM3_TECH.md 6.3)
    char peaks[3 * kTravelLocations + 1], flakes[4 * kTravelLocations + 1], bcs[4 * kTravelLocations + 1];
    int np = 0, nf = 0, nb = 0;
    for (int l = 0; l < kTravelLocations; l++) {
        int missions = 0;
        for (int m = 0; m < 88; m++)
            missions += cBELibrary_missionInfo[m].locationID == l;
        np += snprintf(peaks + np, sizeof peaks - (size_t)np, "%s%d", l ? "," : "", cBELibrary_locationDB[l].segmentID);
        nf += snprintf(flakes + nf, sizeof flakes - (size_t)nf, "%s%d", l ? "," : "", cBELibrary_secCollectibles[l]);
        nb += snprintf(bcs + nb, sizeof bcs - (size_t)nb, "%s%d", l ? "," : "", missions);
    }
    HostLog("ctm", "totals peaks %s collectibles %s big_challenges %s", peaks, flakes, bcs);
    exit(ok ? 0 : 3);
}

/** Round K5: profile @p profile's record of character @p character while a segment's careers are pinned, else 0. */
extern "C" const unsigned char* PcCtmRecordNow(int profile, int character)
{
    if (!sCfg.on || profile < 0 || profile >= kCareers || character < 0 || character >= kPcCtmRecords)
        return 0;
    return (const unsigned char*)&cBELibrary_profileLib[profile][character];
}

/**
 * Round K5 (a test: SSX3_CTM_SAVE_TEST=DIR): the game's own save of profile 0 and the options, as Save game builds
 * them for the card (cBESaveInterface::generateSaveProfile(0), generateSaveGame()), into DIR/save_N_profile.bin and
 * DIR/save_N_game.bin, with their SHA-256s logged (@p why: where). In a segment the hooks build the player's own (S14).
 * @return 1 written, 0 without the variable or on a fault
 */
extern "C" int PcCtmSaveDump(int n, const char* why)
{
    const char* dir = getenv("SSX3_CTM_SAVE_TEST");
    cBESaveInterface* save = (cBESaveInterface*)cBE_getInterface_Fv(cBE_getBE(), kBESaveInterface);
    if (!dir || !*dir || !save)
        return 0;
    static const char* const kNames[2] = {"profile", "game"};
    static unsigned char sGame[kGameSaveBytes];
    char line[2][20];
    for (int k = 0; k < 2; k++) {
        const unsigned char* b = (const unsigned char*)(k ? save->generateSaveGame() : save->generateSaveProfile(0));
        const unsigned int size = k ? kGameSaveBytes : kProfileSaveBytes;
        if (k && b) {
            // the options save's six player words keep 23 bits of the game's uninitialized stack (generateSaveGame's
            // bit fields; on the card too): zeroed here, as OwnGameSave's, and the checksum made again
            memcpy(sGame, b, kGameSaveBytes);
            for (int i = 0; i < 6; i++) {
                unsigned int w;
                memcpy(&w, sGame + kOptionBytes + kHighScoreBytes + 4 * i, 4);
                w &= 0x1FFu;                    // iUseDualShock (bit 0), cControlMap (bits 1-8)
                memcpy(sGame + kOptionBytes + kHighScoreBytes + 4 * i, &w, 4);
            }
            const int crc = MEM_crc16(sGame, kGameSaveBytes - 4, kSaveSeed);
            memcpy(sGame + kGameSaveBytes - 4, &crc, 4);
            b = sGame;
        }
        char path[kSaveFsPathMax + 64];
        unsigned char sum[kPcCtmHashBytes];
        char hex[65];
        snprintf(path, sizeof path, "%s" SAVEFS_SEP "save_%d_%s.bin", dir, n, kNames[k]);
        if (!b || SaveFsWriteAtomic(path, b, size) != 0) {
            HostLog("ctm", "SSX3_CTM_SAVE_TEST: save %d's %s could not be written (%s)", n, kNames[k], why);
            return 0;
        }
        PcCtmSha256(b, size, sum);
        PcCtmHex(sum, hex);
        snprintf(line[k], sizeof line[k], "%.16s", hex);
    }
    HostLog("ctm", "SSX3_CTM_SAVE_TEST: save %d (%s): the profile save %s, the options save %s, the race tables now "
            "%08x", n, why, line[0], line[1], PcRaceOwnTablesHashNow());
    return 1;
}
