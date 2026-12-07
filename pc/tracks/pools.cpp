// pc/tracks/pools.cpp: the world cache's block pools on the host (track import round T0c; notes/tracks/T0.md 8,
// PLAN.md D9 and D14). Host build only.
//
// cWorldCache::init builds a cWorldMemoryMan each time a world loads, and its constructor sizes the three block pools
// from the data table cWorldMemoryMan_m_BlockMemType: on the PS2 2 x 16 KB (sections named ASKY..ESKY), 0 x 32 KB and
// 53 x 128 KB (every other section), 6.8 MB in all. Each section packs its resources into blocks of its pool.
// cWorldBlockAllocator::getFreeBlock has no empty check (a dry pool is a null dereference), and
// cSectionBlockAllocator::allocate never fails: a resource bigger than a block takes a fresh block and runs past it.
//  - PcTracksPoolsInit (at boot, from the overlay's file listing, before any world loads): the host's block counts,
//    kHostBlocks (D14: a PS2-era limit raised for imported tracks). The block sizes stay the PS2's, so the largest
//    resource a section may hold is unchanged: 128 KB, 16 KB in a sky section.
//  - Hook world_alloc (cWorldCache::addBxStreamDataTest, once a stream block's memory is taken): the guard and the
//    counters. A section resource bigger than its pool's block stops the game (HostFatal: its section, type, RID,
//    size): imported data is the first that can do it, and the overrun would corrupt the next block without a sign.
//    The counters (since the last game_start): each pool's low-water mark, the largest section resource, and the
//    stream blocks allocated from race tick 1 on, by bank (the residency gate, PLAN.md 6: a section block after the
//    start is a section page loaded again; shared blocks are the tree pages' textures).
//  - PcTracksPoolsReport: one log line with the counters, when the game module ends (hook fe_start) and at exit
//    (SSX3_EXIT_TICK), if a track held location 22 or SSX3_WORLD_POOLS=1 (the retail baseline).
#include <stdio.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include <new>

#include "ai/ai.h"
#include "main/game.h"
#include "object/instanceman.h"
#include "main/ssxapp.h"
#include "world/worldcache.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "pc_hook.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atexit(void (*fn)(void));

/** One row of cWorldMemoryMan_m_BlockMemType (src/world/worldcache.cpp's view of it). */
struct PcBlockMemType {
    int id;
    int count;                  // blocks in the pool
    int blockSize;              // bytes per block
};
extern PcBlockMemType cWorldMemoryMan_m_BlockMemType[];

enum { kPools = 3 };

/**
 * The host's block counts per pool (the PS2's: 2, 0, 53). 16 KB: 8 (a sky section of up to 8 blocks, or skies
 * swapping). 128 KB: 96 = 12 MB, a 5-6 MB imported course section (PLAN.md 2.3) twice over, or a retail location's
 * 6.1 MB with 5.9 MB to spare. 5.6 MB more of the 48 MB game heap, taken when a world loads.
 */
static const int kHostBlocks[kPools] = {8, 0, 96};

/** The counters of the world loaded since the last game_start. */
static struct {
    int inited;                 // PcTracksPoolsInit ran
    int seen;                   // a stream block was allocated (a world is loaded)
    int track;                  // a track held location 22 meanwhile
    int report;                 // SSX3_WORLD_POOLS
    unsigned int low[kPools];   // the fewest free blocks seen
    unsigned int total[kPools];
    int largest;                // the largest section resource: size, type, RID
    int largestType;
    unsigned int largestKey;
    int lateSection;            // stream blocks allocated from race tick 1 on: section banks, the shared bank
    int lateShared;
} s;

/** Formats the tResourceID @p key as section:index ("sh" for the shared bank) into @p out (24 bytes). */
static void Rid(unsigned int key, char* out)
{
    unsigned int bank = key & 0xFF, index = key >> 8;
    if (bank == cWorldCache::kSharedBank)
        snprintf(out, 24, "sh:%u", index);
    else
        snprintf(out, 24, "%u:%u", bank, index);
}

/** Clears the counters: no world seen, no track, every low-water mark at its maximum. */
static void Reset(void)
{
    s.seen = 0;
    s.track = 0;
    s.largest = 0;
    s.largestType = -1;
    s.largestKey = 0xFFFFFFFFu;
    s.lateSection = 0;
    s.lateShared = 0;
    for (int i = 0; i < kPools; i++) {
        s.low[i] = 0xFFFFFFFFu;
        s.total[i] = 0;
    }
}

extern "C" void PcTracksPoolsReport(void)
{
    if (!s.seen || !(s.track || s.report))
        return;
    char rid[24];
    Rid(s.largestKey, rid);
    HostLog("tracks", "world pools (block size: low-water free of total): 16 KB %u of %u, 32 KB %u of %u, 128 KB %u of "
            "%u; largest section resource %d bytes (type %d, RID %s); from race tick 1: %d section and %d shared "
            "stream blocks allocated", s.low[0], s.total[0], s.low[1], s.total[1], s.low[2], s.total[2], s.largest,
            s.largestType, rid, s.lateSection, s.lateShared);
}

extern "C" void PcTracksPoolsReset(void)
{
    Reset();
}

/**
 * The instance pool's records on an imported track (SSX 3: 64, cGame::load's cInstanceMan(0x80, 0x40)). Only the
 * spline modifiers take them: an AddSpline one, an AddMultiSpline NumModels (SSX 2000's SplinePaths: 80 on Snow
 * Dream, OG.md 24.2). cInstanceMan::allocInstance has no empty check, so the compiler refuses a world whose scripts
 * could take more (compile.py HOST_INSTANCES). 176 bytes each: 45 KB of the game heap, taken at the game's load.
 */
enum { kHostInstances = 256 };

/**
 * instance_pool (cGame::load, after the instance manager is made): on an imported track, the manager is made again in
 * place with kHostInstances records (SSX 3's own tracks keep their 64 and their heap). In game memory as SSX 3's.
 * @param game  the game being loaded
 */
extern "C" void PcHook_instance_pool(cGame* game)
{
    cInstanceMan* m = game->InstanceMan;
    if (!PcTracksActive() || !m)
        return;
    m->~cInstanceMan();
    new (m) cInstanceMan(0x80, kHostInstances);
}

extern "C" void PcTracksPoolsInit(void)
{
    if (s.inited)
        return;
    s.inited = 1;
    const char* rep = getenv("SSX3_WORLD_POOLS");
    s.report = rep && *rep == '1';
    Reset();
    for (int i = 0; i < kPools; i++)
        cWorldMemoryMan_m_BlockMemType[i].count = kHostBlocks[i];
    atexit(PcTracksPoolsReport);
}

/**
 * world_alloc (cWorldCache::addBxStreamDataTest, after the switch that takes a stream block's memory): the guard and
 * the counters (see the file comment).
 * @param cache  the world cache
 * @param type   the block's eBxStreamDataType
 * @param key    its tResourceID (index << 8 | section; section 0xFF: the shared bank)
 * @param size   its size in bytes
 * @param data   the memory taken (kStreamNoRoom when the game heap had none: the stream retries)
 */
extern "C" void PcHook_world_alloc(struct cWorldCache* cache, int type, unsigned int key, int size, void* data)
{
    (void)data;
    unsigned int bank = key & 0xFF;
    cWorldMemoryMan* mem = cache->m_pWorldMemMan;
    s.seen = 1;
    s.track |= PcTracksActive();
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (ai && ai->EventTimerTick >= 1)
        (bank == cWorldCache::kSharedBank ? s.lateShared : s.lateSection)++;
    for (int i = 0; i < kPools; i++) {
        s.total[i] = mem->m_BlockAllocator[i].m_uiTotalBlocks;
        if (mem->m_BlockAllocator[i].m_uiNumFreeBlocks < s.low[i])
            s.low[i] = mem->m_BlockAllocator[i].m_uiNumFreeBlocks;
    }
    if (bank == cWorldCache::kSharedBank || type == kBxStreamData_AIPath || !mem->m_pSectionAllocator[bank])
        return;
    if (size > s.largest) {
        s.largest = size;
        s.largestType = type;
        s.largestKey = key;
    }
    cWorldBlockAllocator* pool = mem->m_pSectionAllocator[bank]->m_pBlockAllocator;
    if ((unsigned int)size > pool->m_uiBlockSize) {
        char rid[24];
        Rid(key, rid);
        HostFatal("tracks", "world section %u: a type-%d resource (RID %s) of %d bytes is bigger than its pool's "
                  "%u-byte blocks: it would run past its block (cSectionBlockAllocator::allocate does not check)",
                  bank, type, rid, size, pool->m_uiBlockSize);
    }
}
