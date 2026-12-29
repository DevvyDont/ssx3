/**
 * @file heapguard.cpp
 * @brief SSX3_HEAP_GUARD: a test switch that catches overruns of the game heap's blocks early (round N11,
 *        docs/online/SESSION.md section 26). Host only, off by default; it changes no simulation state.
 *
 * SSX 3 sizes much of its per-player state for its two humans; online races run six (the replay's key frames past
 * their 0x14000 blocks, N10; a look's parts past a list of 52, N9). Such an overrun writes the next heap block and
 * shows up much later, somewhere else. With `SSX3_HEAP_GUARD=1`:
 * - **Canaries:** every block cMemMan_alloc serves from the game heap's bottom or its block pools (the tagged operator
 *   new; heap_guard_size / heap_guard_alloc) gets kRoom more bytes: a pattern from the requested size to the block's
 *   end, then a trailer {requested size, tag, check}. cMemMan_internalBlockSize answers the requested size
 *   (heap_guard_block_size), so the game's resize and the replay's frame room see the block they asked for.
 * - **Checked on free** (heap_guard_free) and **each game tick** (PcHeapGuardTick, from update_end): the tick walks
 *   the dynamic heap's chunks (dlmalloc 2.7: each chunk's size, its successor up to the top chunk) and checks the
 *   pattern of every guarded block in use; a "LoadList" block (tRiderLoadList) also has its two counts checked
 *   against its 40 entries.
 * - **The report:** `heap guard: OVERRUN of block B (TAG, N bytes) by K bytes at race tick T (where): bytes ...`, the
 *   first bytes written past its end, and for a broken chunk header the block before it (its tag): the block's owner
 *   is the writer in the cases met so far (its own code writes past its end). `SSX3_HEAP_GUARD_FATAL=1` ends the run
 *   at the first report.
 * - **The writer** (Linux; `SSX3_HEAP_GUARD_WATCH=TAG`): the canaries of the last four blocks of that tag get a
 *   hardware write watch each (host/plat/memwatch.c: perf_event_open, user space, the allocating thread); a write
 *   logs the writing instruction's address and a backtrace. A deterministic run (lockstep, a descriptor) repeats
 *   the overrun found by the plain guard, so the second run names the writer.
 * Blocks from the heap's top (cMemMan_alloc's headersize), the presentation pool and the other allocators carry no
 * trailer and are skipped. The guard is the same on every machine of a race or none (the blocks grow): a test runs it
 * everywhere or anywhere; the simulation's hashes do not see block sizes.
 */
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "bx/dynamicmemman.h"
#include "ai/rider.h"

#include "../host/plat/hostlog.h"
#include "../host/plat/memwatch.h"
#include "net/heapbase.h"

extern "C" char* getenv(const char* name);
extern "C" void MUTEX_lock(void* mutex);
extern "C" void MUTEX_unlock(void* mutex);
extern "C" int cMemBlockMan_blockSize(void* self);
extern void* cMemMan_m_mutex[16];
extern char TheDynamicMemMan[];
unsigned int PcGuardUsable(void* list, void* item) __asm__("dlmalloc_usable_size__14cDynamicMemManPv");
extern "C" int PcRaceTick(void);           // pc/net/race.cpp: the race tick, -1 outside a running race

namespace {

const unsigned int kRoom = 32;             ///< bytes added to each guarded block (the pattern and the trailer)
const unsigned int kMagic = 0x47554152u;   ///< "GUAR", folded into each trailer's check word
const unsigned char kFill = 0xFD;          ///< the pattern past the requested size
const int kLoadListMax = 40;               ///< tRiderLoadList::LoadList's entries

/** A guarded block's last 12 bytes. */
struct Trailer {
    unsigned int size;                     ///< the bytes the game asked for
    const char* tag;                       ///< cMemMan_alloc's name (the image's string)
    unsigned int check;                    ///< kMagic ^ size ^ tag
};

struct GuardState {
    int on;                                ///< SSX3_HEAP_GUARD
    int fatal;                             ///< SSX3_HEAP_GUARD_FATAL
    int read;                              ///< the environment read
    unsigned int reports;                  ///< overruns past a block's slack (at most kMaxReports logged)
    unsigned int slackOnly;                ///< overruns within the slack (no other block written)
    unsigned int guarded, ticks;           ///< blocks guarded, ticks walked
    const char* watch;                     ///< SSX3_HEAP_GUARD_WATCH's tag
} g;

const unsigned int kMaxReports = 32;

void ReadEnv()
{
    if (g.read)
        return;
    g.read = 1;
    const char* e = getenv("SSX3_HEAP_GUARD");
    g.on = e && *e && *e != '0';
    const char* f = getenv("SSX3_HEAP_GUARD_FATAL");
    g.fatal = f && *f && *f != '0';
    const char* w = getenv("SSX3_HEAP_GUARD_WATCH");
    g.watch = w && *w ? w : 0;
    if (g.on)
        HostLog("guard", "SSX3_HEAP_GUARD: %u bytes of canary and trailer on each game heap block, checked on free and "
                "each tick%s%s", kRoom, g.watch ? "; watching the blocks tagged " : "", g.watch ? g.watch : "");
}

/** The usable bytes of a game heap block (cMemMan_internalBlockSize's rule, without the guard's answer). */
unsigned int Usable(void* block)
{
    unsigned int n = (unsigned int)cMemBlockMan_blockSize(block);
    return n ? n : PcGuardUsable(TheDynamicMemMan, block);
}

/** @return the block's trailer when the block is guarded and the trailer whole, else 0 */
Trailer* TrailerOf(void* block, unsigned int usable)
{
    if (!block || usable < kRoom)
        return 0;
    Trailer* t = (Trailer*)((char*)block + usable - sizeof(Trailer));
    if (t->check != (kMagic ^ t->size ^ (unsigned int)(size_t)t->tag) || t->size + kRoom > usable)
        return 0;
    return t;
}

/** The usable bytes a block of @p req bytes has without the guard: a pool's slot (cMemMan_internalAlloc: 1-0x200
 * bytes), or dlmalloc's chunk (16-aligned with its 4-byte header) less the header. */
unsigned int SlackEnd(unsigned int req)
{
    if (req && req <= 0x200) {
        unsigned int slot = 8;
        while (slot < req)
            slot *= 2;
        return slot;
    }
    return ((req + 4 + 15) & ~15u) - 4;
}

/** Overruns that stay within the slack (no other block touched): reported once per tag, then counted. */
struct SlackTags {
    const char* tag[16];
    unsigned int n;
} slack;

void Report(const char* what, void* block, const Trailer* t, unsigned int bad, const char* where)
{
    int inSlack = bad && t->size + bad <= SlackEnd(t->size);
    if (inSlack) {
        g.slackOnly++;
        for (unsigned int i = 0; i < slack.n && i < 16; i++)
            if (slack.tag[i] == t->tag)
                return;
        if (slack.n < 16)
            slack.tag[slack.n++] = t->tag;
    } else {
        g.reports++;
    }
    if (inSlack || g.reports <= kMaxReports) {
        const unsigned char* p = (const unsigned char*)block + t->size;
        char hex[3 * 16 + 1] = {0};
        for (int i = 0; i < 16 && t->size + i < t->size + kRoom - sizeof(Trailer); i++)
            snprintf(hex + 3 * i, 4, "%02x ", p[i]);
        HostLog("guard", "heap guard: %s of block %p (%s, %u bytes) by %u bytes at race tick %d (%s)%s; first bytes "
                "past its end: %s", what, block, t->tag ? t->tag : "?", t->size, bad, PcRaceTick(), where,
                inSlack ? ", within the slack it has without the guard (no other block written; this tag's first, "
                "the others counted)" : "", hex);
        PlatWatchBacktrace();
    }
    if (g.fatal && !inSlack)
        HostFatal("guard", "SSX3_HEAP_GUARD_FATAL: the first overrun ends the run");
}

/** The overruns reported (a ring): a block is reported again only when its overrun reaches further. */
struct Seen16 {
    const void* block[16];
    unsigned int bytes[16];
    unsigned int next;
} seen;

/** @return 1 when @p block's overrun of @p bytes was reported already (else it is noted) */
int Seen(const void* block, unsigned int bytes)
{
    for (int i = 0; i < 16; i++)
        if (seen.block[i] == block && seen.bytes[i] >= bytes)
            return 1;
    unsigned int k = seen.next++ % 16;
    seen.block[k] = block;
    seen.bytes[k] = bytes;
    return 0;
}

/** Checks a guarded block's pattern and its tag's own bounds; reports and @return 1 when broken. */
int CheckBlock(void* block, const Trailer* t, unsigned int usable, const char* where)
{
    const unsigned char* p = (const unsigned char*)block;
    unsigned int end = usable - sizeof(Trailer), last = 0;
    for (unsigned int i = t->size; i < end; i++)
        if (p[i] != kFill)
            last = i + 1;
    if (last) {
        if (!Seen(block, last - t->size))
            Report("OVERRUN", block, t, last - t->size, where);
        return 1;
    }
    if (t->tag && !strcmp(t->tag, "LoadList") && t->size >= sizeof(tRiderLoadList)) {
        const tRiderLoadList* l = (const tRiderLoadList*)block;
        if (l->MdlLoadNum < 0 || l->TexLoadNum < 0 || l->MdlLoadNum + l->TexLoadNum > kLoadListMax) {
            HostLog("guard", "heap guard: rider load list %p holds %d model and %d texture files (%d entries)", block,
                    l->MdlLoadNum, l->TexLoadNum, kLoadListMax);
            Report("LIST PAST ITS ENTRIES", block, t, 0, where);
            return 1;
        }
    }
    return 0;
}

/** SSX3_HEAP_GUARD_WATCH: the newest blocks' canaries, one per hardware watch (four, in turn). */
struct Watch {
    void* at[4];
    unsigned int next;
} w;

void Arm(void* canary)
{
    unsigned int k = w.next++ % 4;
    w.at[k] = canary;
    if (PlatWatchArm((int)k, canary) != 0)
        HostLog("guard", "heap guard: no hardware watch for %p (Linux only; or the kernel refused)", canary);
}

/** Walks the dynamic heap's chunks: their sizes up to the top chunk and each guarded block in use. */
void Walk(const char* where)
{
    const cDynamicMemMan* dm = (const cDynamicMemMan*)TheDynamicMemMan;
    if (!dm->MallocState || !dm->Heap || !dm->MallocState->top)
        return;
    const char* top = (const char*)dm->MallocState->top;
    const char* p = dm->Heap;               // the first chunk: its memory 16-aligned (MALLOC_ALIGNMENT), as sYSMALLOc
    if (((size_t)p + 8) & 15)               // places it on the core
        p += 16 - (((size_t)p + 8) & 15);
    const Trailer* lastTrailer = 0;
    void* lastBlock = 0;
    while (p < top) {
        const malloc_chunk* c = (const malloc_chunk*)p;
        unsigned int size = c->size & ~3u;
        if (size < 16 || (size & 7) || p + size > top) {
            if (lastTrailer && g.reports < kMaxReports)
                HostLog("guard", "heap guard: the chunk header at %p is broken (size word 0x%08x); the block "
                        "before it: %p (%s, %u bytes)", p, c->size, lastBlock,
                        lastTrailer->tag ? lastTrailer->tag : "?", lastTrailer->size);
            else if (g.reports < kMaxReports)
                HostLog("guard", "heap guard: the chunk header at %p is broken (size word 0x%08x)", p, c->size);
            static Trailer unknown = {0, "?", 0};
            Report("BROKEN CHUNK", lastBlock ? lastBlock : (void*)p, lastTrailer ? lastTrailer : &unknown, 0, where);
            return;
        }
        const malloc_chunk* next = (const malloc_chunk*)(p + size);
        void* mem = (void*)(p + 8);
        if (next->size & 1) {                   // in use (or a fast bin's: its trailer was cleared at its free)
            unsigned int usable = size - 4;
            Trailer* t = TrailerOf(mem, usable);
            if (t) {
                CheckBlock(mem, t, usable, where);
                lastTrailer = t;
                lastBlock = mem;
            } else {
                lastTrailer = 0;
                lastBlock = 0;
            }
        } else {
            lastTrailer = 0;
            lastBlock = 0;
        }
        p += size;
    }
    if (p != top)
        HostLog("guard", "heap guard: the chunks end at %p, not at the top chunk %p", p, top);
}

} // namespace

/**
 * heap_guard_size (cMemMan_alloc, before the allocation): a guarded block asks for kRoom more bytes.
 * @param size       the bytes asked for (grown here)
 * @param headersize cMemMan_alloc's fourth argument: nonzero (the heap's top) is not guarded
 */
extern "C" void PcHook_heap_guard_size(int* size, int headersize)
{
    ReadEnv();
    if (g.on && headersize == 0 && *size > 0)
        *size += (int)kRoom;
    if (PcHeapBaseSide >= 0 && headersize == 0)     // round LODGE1: a co-op world's small blocks and the menus'
        PcHeapBaseAlloc();
}

/**
 * heap_guard_alloc (cMemMan_alloc, after the allocation and its fill): writes the block's pattern and trailer.
 * @param block      the block (0: failed)
 * @param size       the bytes allocated (heap_guard_size's grown size)
 * @param name       the block's tag
 * @param headersize as heap_guard_size's
 */
extern "C" void PcHook_heap_guard_alloc(void* block, int size, const char* name, int headersize)
{
    if (PcHeapBaseSide == 1 && headersize == 0)
        PcHeapBaseShift(name);
    if (!g.on || !block || headersize != 0 || size <= (int)kRoom)
        return;
    unsigned int usable = Usable(block);
    if (usable < (unsigned int)size)
        return;
    unsigned int req = (unsigned int)size - kRoom;
    memset((char*)block + req, kFill, usable - sizeof(Trailer) - req);
    Trailer* t = (Trailer*)((char*)block + usable - sizeof(Trailer));
    t->size = req;
    t->tag = name;
    t->check = kMagic ^ req ^ (unsigned int)(size_t)name;
    g.guarded++;
    if (g.watch && name && !strcmp(name, g.watch))
        Arm((char*)block + req);
}

/**
 * heap_guard_block_size (cMemMan_internalBlockSize): a guarded block's size is the size asked for.
 * @param block the block
 * @param size  its usable size (replaced by the requested size)
 */
extern "C" void PcHook_heap_guard_block_size(void* block, unsigned int* size)
{
    if (!g.on)
        return;
    const Trailer* t = TrailerOf(block, *size);
    if (t)
        *size = t->size;
}

/**
 * heap_guard_free (cMemMan_internalFree, before the game's free): checks a guarded block, then clears its trailer.
 * @param block the block being freed
 */
extern "C" void PcHook_heap_guard_free(void* block)
{
    if (!g.on || !block)
        return;
    unsigned int usable = Usable(block);
    Trailer* t = TrailerOf(block, usable);
    if (!t)
        return;
    CheckBlock(block, t, usable, "its free");
    t->check = 0;
    for (int i = 0; i < 16; i++)            // (a block made later at this address is reported afresh)
        if (seen.block[i] == block)
            seen.block[i] = 0;
    for (int k = 0; k < 4; k++)
        if (w.at[k] && (char*)w.at[k] >= (char*)block && (char*)w.at[k] < (char*)block + usable) {
            PlatWatchDisarm(k);
            w.at[k] = 0;
        }
}

/** Each game tick (pc/net/rollback.cpp, update_end): walks the game heap under the memory manager's mutex. */
extern "C" void PcHeapGuardTick(void)
{
    if (!g.on)
        return;
    MUTEX_lock(cMemMan_m_mutex);
    Walk("the tick's end");
    MUTEX_unlock(cMemMan_m_mutex);
    if ((++g.ticks % 3600) == 0)
        HostLog("guard", "heap guard: %u ticks walked, %u blocks guarded, %u overruns, %u within a slack", g.ticks,
                g.guarded, g.reports, g.slackOnly);
}
