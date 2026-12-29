/**
 * @file heapbase.cpp
 * @brief Round LODGE1 (docs/online/CTM3_TECH.md 5.6): every load of a co-op world starts from the same game heap.
 *
 * A rider back from its lodge loads the segment it left again and puts its own snapshot of it back
 * (pc/net/snapjoin.cpp): what the snapshot does not hold (the sound's and the file layer's live state, the host's
 * caches) points at the blocks of the new load, so the new load must place every block where the old one did. The
 * game's own load does, given the same heap to start from (measured: the same addresses in two processes), and the
 * heap it finds differs in the front end's string files alone: they are loaded with the menus, wherever the segment
 * before left room, and unloaded only once the game has loaded (cGame::gainFocus). They go here, before the load's
 * first block: nothing reads them once the front end is purged (the loading screen's texts are the hub's own).
 *
 * The pools of small blocks need more: some 50 of their slots outlive a world or belong to the menus, which are freed
 * only once the world has loaded, and they lie elsewhere at every load; a load that fills the gaps between them ends
 * with the same slots in use and other objects in them. So a co-op world takes its slots from a line up (kLine), the
 * menus and what outlives a world from the pool's start, and the free lists are put in that order at the load's
 * start, at its first block and once the menus are gone. In between a slot freed last would be handed out first, so
 * every allocation looks which side of the line it is due (PcHeapBaseAlloc).
 */
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "bx/appman.h"
#include "main/ssxapp.h"
#include "util/locale.h"

#include "bx/dynamicmemman.h"
#include "bx/memblockman.h"
#include "bx/memory.h"
#include "bx/memnew.h"
#include "ealib/filesys.h"

#include "../../host/plat/hostlog.h"
#include "../ctm/ctm.h"
#include "../ctm/world.h"
#include "heapbase.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

extern "C" char* getenv(const char* name);
extern "C" int atoi(const char* s);
extern "C" void MUTEX_lock(void* mutex);
extern "C" void MUTEX_unlock(void* mutex);
extern void* cMemMan_m_mutex[16];
extern char TheDynamicMemMan[];
extern volatile int GfxTextureSide;                      // host/gfx/nullgraphicsman.h
extern "C" int cOVStateManager_mStatus;
extern "C" int PcNetSessionOn(void);        // pc/net/netgame.cpp
extern void *cMemBlockMan_m_container8, *cMemBlockMan_m_container16, *cMemBlockMan_m_container32,
    *cMemBlockMan_m_container64, *cMemBlockMan_m_container128, *cMemBlockMan_m_container256,
    *cMemBlockMan_m_container512;

namespace {

enum { kPools = 7, kMaxSlots = 3200 };

/** One of the game heap's pools of small blocks (bx/memblockman.h): its slots, then its free list's head. */
struct Pool {
    char* base;
    unsigned int size, count;
};

int Pools(Pool* out)
{
    void* const at[kPools] = {cMemBlockMan_m_container8, cMemBlockMan_m_container16, cMemBlockMan_m_container32,
                              cMemBlockMan_m_container64, cMemBlockMan_m_container128, cMemBlockMan_m_container256,
                              cMemBlockMan_m_container512};
    static const unsigned int kSize[kPools] = {8, 16, 32, 64, 128, 256, 512};
    static const unsigned int kCount[kPools] = {256, 512, 768, 3200, 1200, 512, 256};
    for (int i = 0; i < kPools; i++) {
        if (!at[i])
            return 0;
        out[i].base = (char*)at[i];
        out[i].size = kSize[i];
        out[i].count = kCount[i];
    }
    return kPools;
}

/** @p p's free slots into @p isFree. @return how many, -1 when the list is broken */
int FreeSlots(const Pool& p, unsigned char* isFree)
{
    memset(isFree, 0, p.count);
    int n = 0;
    for (char* b = *(char**)(p.base + p.size * p.count); b; b = *(char**)b) {
        const unsigned int off = (unsigned int)(b - p.base);
        if (off >= p.size * p.count || off % p.size || isFree[off / p.size])
            return -1;
        isFree[off / p.size] = 1;
        n++;
    }
    return n;
}

/** The slot of each pool a co-op world's own blocks start at. */
const unsigned int kLine[kPools] = {100, 240, 400, 1200, 300, 150, 100};
int sAbove = -1;                            // slots above the lines in use as the load started (0: as others)
unsigned int sWorld;                        // the layout at the barrier (PcHeapBaseWorld)
int sQueries;                               // this load's painter queries so far (PcHeapBaseShift)

/**
 * Every pool's free list by address: a slot is handed out by what is free, not by the order it was freed in.
 * @param world  the slots from kLine up first, then those below; 0: from the pool's start
 */
int SortPools(int world)
{
    Pool pool[kPools];
    static unsigned char isFree[kMaxSlots];
    for (int i = 0, n = Pools(pool); i < n; i++) {
        if (FreeSlots(pool[i], isFree) < 0)
            return 0;
        char** link = (char**)(pool[i].base + pool[i].size * pool[i].count);
        const unsigned int from = world ? kLine[i] : 0;
        for (unsigned int j = 0; j < pool[i].count; j++) {
            const unsigned int k = (from + j) % pool[i].count;
            if (isFree[k]) {
                *link = pool[i].base + k * pool[i].size;
                link = (char**)*link;
            }
        }
        *link = 0;
    }
    return 1;
}

/** The slots in use above the lines; the first few logged as @p name when given. */
int Above(const char* name)
{
    Pool pool[kPools];
    static unsigned char isFree[kMaxSlots];
    int n = 0;
    MUTEX_lock(cMemMan_m_mutex);
    for (int i = 0, m = Pools(pool); i < m; i++) {
        FreeSlots(pool[i], isFree);
        for (unsigned int k = kLine[i]; k < pool[i].count; k++)
            if (!isFree[k] && n++ < 4 && name) {
                const unsigned int* w = (const unsigned int*)(pool[i].base + k * pool[i].size);
                HostLog("heap", "co-op world, %s: slot %u of the %u-byte pool is in use: %08x %08x", name, k,
                        pool[i].size, w[0], w[1]);
            }
    }
    MUTEX_unlock(cMemMan_m_mutex);
    return n;
}

/** A test's aid (SSX3_HEAP_LIST=DIR): the heap's blocks and the pools' slots in use, as DIR/PID_N_NAME. */
void List(const char* name)
{
    const char* dir = getenv("SSX3_HEAP_LIST");
    if (!dir)
        return;
    static int n;
    char path[512];
    snprintf(path, sizeof path, "%s/%d_%02d_%s", dir, (int)getpid(), ++n, name);
    FILE* f = fopen(path, "w");
    if (!f)
        return;
    const cDynamicMemMan* dm = (const cDynamicMemMan*)TheDynamicMemMan;
    const char *top = (const char*)dm->MallocState->top, *p = dm->Heap;
    if (((size_t)p + 8) & 15)
        p += 16 - (((size_t)p + 8) & 15);
    while (p < top) {
        const unsigned int size = ((const malloc_chunk*)p)->size & ~3u;
        if (size < 16 || p + size > top)
            break;
        const unsigned int* w = (const unsigned int*)(p + 8);
        fprintf(f, "%p %u %s %08x %08x\n", (const void*)p, size,
                ((const malloc_chunk*)(p + size))->size & 1 ? "used" : "free", w[0], w[1]);
        p += size;
    }
    Pool pool[kPools];
    static unsigned char isFree[kMaxSlots];
    for (int i = 0, m = Pools(pool); i < m; i++) {
        FreeSlots(pool[i], isFree);
        for (unsigned int k = 0; k < pool[i].count; k++)
            if (!isFree[k]) {
                const unsigned int* w = (const unsigned int*)(pool[i].base + k * pool[i].size);
                fprintf(f, "%p %u slot %08x %08x\n", (const void*)w, pool[i].size, w[0], w[1]);
            }
    }
    for (const FILEBIG_def* b = gFileDevice.bigfilelist; b; b = b->next)
        fprintf(f, "%p mounted %.80s\n", (const void*)b, b->handle ? b->handle->name : "-");
    fclose(f);
}

} // namespace

extern "C" unsigned int PcHeapBaseHash(const char* name)
{
    unsigned int h = 2166136261u;
    MUTEX_lock(cMemMan_m_mutex);
    const cDynamicMemMan* dm = (const cDynamicMemMan*)TheDynamicMemMan;
    if (dm->MallocState && dm->Heap && dm->MallocState->top) {
        const char *top = (const char*)dm->MallocState->top, *p = dm->Heap;
        if (((size_t)p + 8) & 15)
            p += 16 - (((size_t)p + 8) & 15);
        while (p < top) {
            const unsigned int size = ((const malloc_chunk*)p)->size & ~3u;
            if (size < 16 || p + size > top)
                break;
            h = (h ^ (size | (((const malloc_chunk*)(p + size))->size & 1))) * 16777619u;
            p += size;
        }
    }
    Pool pool[kPools];
    static unsigned char isFree[kMaxSlots];
    unsigned int g = 2166136261u, world = 2166136261u;
    int used = 0, above = 0;
    for (int i = 0, n = Pools(pool); i < n; i++) {
        used += (int)pool[i].count - FreeSlots(pool[i], isFree);
        for (unsigned int k = 0; k < pool[i].count; k++) {
            g = (g ^ isFree[k]) * 16777619u;
            if (k >= kLine[i]) {
                world = (world ^ isFree[k]) * 16777619u;
                above += !isFree[k];
            }
        }
    }
    List(name);
    MUTEX_unlock(cMemMan_m_mutex);
    HostLog("heap", "co-op world, %s: the heap's blocks %08x, its %d small blocks %08x, the world's %d %08x",
            name, h, used, g, above, world);
    if (!strcmp(name, "start"))
        sAbove = Above(name);
    if (!strcmp(name, "barrier"))
        sWorld = sAbove ? 0 : (h ^ world * 16777619u) | 1u;
    return h;
}

extern "C" unsigned int PcHeapBaseWorld(void)
{
    return sWorld;
}

volatile int PcHeapBaseSide = -1;

extern "C" void PcHeapBaseAlloc(void)
{
    Pool pool[kPools];
    MUTEX_lock(cMemMan_m_mutex);
    const int side = PcHeapBaseSide;
    for (int i = 0, n = side >= 0 ? Pools(pool) : 0; i < n; i++) {
        const Pool& p = pool[i];
        char** const head = (char**)(p.base + p.size * p.count);
        const char* const line = p.base + p.size * kLine[i];
        char *const first = *head, *last = 0, *b = first;
        while (b && (b >= line) != (side != 0)) {       // (the slots freed last, of the wrong side)
            last = b;
            b = *(char**)b;
        }
        if (!last || !b)                        // (right already, or none of the right side left: as it is)
            continue;
        *head = b;
        while (*(char**)b)
            b = *(char**)b;
        *(char**)b = first;
        *(char**)last = 0;
    }
    MUTEX_unlock(cMemMan_m_mutex);
}

static void Order(int world)
{
    MUTEX_lock(cMemMan_m_mutex);
    if (!SortPools(world))
        HostLog("heap", "co-op world: a small-block pool's free list does not read: left as it is");
    MUTEX_unlock(cMemMan_m_mutex);
}

/**
 * A test's aid (SSX3_HEAP_SHIFT; pc/heapguard.cpp, after each block): a load's small blocks in another order, as the
 * section load's timing gives them now and then (round LODGE2). N: N 32-byte blocks are taken before the render
 * state's painter queries and given back after the last, so those lie N slots further up and the load's next blocks
 * fill the gap: the same slots in use at the barrier, other objects in them. N,all: taken as the load starts, and N
 * of 256 bytes too (the world and the texture manager lie further up as well).
 */
static void* sTaken[16];
static int sNumTaken;

static void ShiftTake(int size, int n)
{
    for (int i = 0; i < n && sNumTaken < 16; i++)
        sTaken[sNumTaken++] = cMemMan_alloc(size, "PcHeapBaseShift", 0, 0);
    HostLog("heap", "co-op world: %d %d-byte blocks taken for a while (SSX3_HEAP_SHIFT)", n, size);
}

static void ShiftStart(void)
{
    const char* e = getenv("SSX3_HEAP_SHIFT");
    sNumTaken = sQueries = 0;
    if (e && strstr(e, ",all")) {
        ShiftTake(32, atoi(e));
        ShiftTake(256, atoi(e));
    }
}

extern "C" void PcHeapBaseShift(const char* name)
{
    enum { kQueries = 1 + 72 };             // the world lights' (cWorldLightMan) first, then the render state's
    if (PcHeapBaseSide != 1 || !name || strcmp(name, "WorldPainterQuery"))
        return;
    const char* e = getenv("SSX3_HEAP_SHIFT");
    if (++sQueries == 1 && e && !strstr(e, ",all"))
        ShiftTake(32, atoi(e));
    while (sQueries == kQueries && sNumTaken > 0)
        cMemMan_free(sTaken[--sNumTaken]);
}

/** From game_start (pc/tracks/location.cpp): the loading screen's own small blocks, taken before the load's. */
extern "C" void PcHeapBaseStart(void)
{
    sAbove = -1;
    sWorld = 0;
    PcHeapBaseSide = GfxTextureSide = -1;
    if (!PcCtmWorldOn() || !PcCtmCoop())
        return;
    PcHeapBaseSide = GfxTextureSide = 1;
    Order(1);
    PcHeapBaseHash("start");
}

/** From fe_start (pc/tracks/location.cpp): the menus are loaded while the world still runs, and frees. */
extern "C" void PcHeapBaseMenus(void)
{
    if (PcHeapBaseSide < 0)
        return;
    PcHeapBaseSide = GfxTextureSide = 0;
    Order(0);
}

/** game_focus (cGame::gainFocus, its top): the menus are gone, the slots they leave are not the world's. */
extern "C" void PcHook_game_focus(struct cGame* game)
{
    (void)game;
    if (PcCtmWorldOn() && PcCtmCoop())
        Order(1);
}

/**
 * game_load (cGame::load, its top). First, for any online race: what an overlay of the last one asked for and was not
 * done goes. A load called off at its barrier (a co-op rider on its way back as the partner's world ends) left "go on"
 * there, and the next world's first update took it before it had a state (signal 11 in cOVStateManager_update).
 */
extern "C" void PcHook_game_load(struct cGame* game)
{
    (void)game;
    if (PcNetSessionOn())
        cOVStateManager_mStatus = 0;
    if (!PcCtmWorldOn() || !PcCtmCoop())
        return;
    SSXApp->FELocale->unloadFE();
    Order(1);
    PcHeapBaseHash("load");
    ShiftStart();
}
