// Host platform layer: host objects that stand in for the PS2's game-heap objects (arena.h, PlatHostObjectAlloc;
// docs/online/ROLLBACK_HOST.md). The host's renderer, terrain and pad objects keep host state (host-heap pointers,
// D3D / SDL handles, caches, counters) that a rollback restoring the arena must not revert, so they live in the host
// heap; the game's heap still gets a block of the PS2 object's size at the same point, so the arena's allocations do
// not depend on the back end. Each object carries a header (its stand-in block, size, tag) and is listed for the
// arena dump. Called from the EE threads only (one runs at a time: the baton), so no lock.
//
// Round K12b (docs/online/CTM3_TECH.md 5.6): the objects come from a host region at a fixed address on both hosts
// (kRegionBase, reserved at static initialisation, before the window and the renderer take address space), first fit
// with coalescing frees, so the game's pointers to them (cGraphicsMan_TheGraphicsMan, the arena's words: K0 found 10
// that differed between two Windows processes) are the same in every process of a build: a snapshot join's restore
// moves the partner's set into a new process as it is. The region taken (another mapping there), the host heap as
// before, logged; the join's restore keeps this process's pointers then (pc/net/snapjoin.cpp).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "arena.h"
#include "hostlog.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif

extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
void cMemMan_free(void* p);

namespace {

/** The header right before each host object (the object 64-byte aligned, as the game's heap would align it). */
struct sHostObject {
    sHostObject* next;
    void* standIn;              ///< the PS2-sized block in the game's heap, or 0
    unsigned int size;
    const char* tag;
    void* raw;                  ///< the block holding header and object (the region's, or malloc's)
    unsigned int whole;         ///< its bytes
};

const unsigned int kAlign = 64;

sHostObject* gObjects;          ///< the live ones, newest first

const unsigned int kRegionBase = 0x0F000000u;   ///< above the game's 128 MB, below the EE mirrors' 256 MB mask
const unsigned int kRegionSize = 16u << 20;
const int kMaxFree = 256;

struct sRegion {
    char* base;                 ///< 0: not reserved (the host heap)
    int tried;
    unsigned int freeOff[kMaxFree], freeLen[kMaxFree];  ///< free spans by offset (the first: the untouched rest)
    int nfree;
    unsigned int peak;
} gRegion;

void RegionReserve()
{
    if (gRegion.tried++)
        return;
#ifdef _WIN32
    void* p = VirtualAlloc((void*)(unsigned long)kRegionBase, kRegionSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#else
    void* p = mmap((void*)(unsigned long)kRegionBase, kRegionSize, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p == MAP_FAILED)
        p = 0;
    else if (p != (void*)(unsigned long)kRegionBase) {
        munmap(p, kRegionSize);
        p = 0;
    }
#endif
    if (p) {
        gRegion.base = (char*)p;
        gRegion.freeOff[0] = 0;
        gRegion.freeLen[0] = kRegionSize;
        gRegion.nfree = 1;
    }
}

/** Static initialisation: the region before anything else takes the address space. */
struct sRegionInit {
    sRegionInit() { RegionReserve(); }
} gRegionInit;

/** @p n bytes (a multiple of kAlign) from the region, first fit; 0 when it has no room. */
char* RegionAlloc(unsigned int n)
{
    for (int i = 0; gRegion.base && i < gRegion.nfree; i++) {
        if (gRegion.freeLen[i] < n)
            continue;
        char* p = gRegion.base + gRegion.freeOff[i];
        gRegion.freeOff[i] += n;
        gRegion.freeLen[i] -= n;
        if (!gRegion.freeLen[i]) {
            memmove(&gRegion.freeOff[i], &gRegion.freeOff[i + 1], (gRegion.nfree - i - 1) * sizeof(unsigned int));
            memmove(&gRegion.freeLen[i], &gRegion.freeLen[i + 1], (gRegion.nfree - i - 1) * sizeof(unsigned int));
            gRegion.nfree--;
        }
        const unsigned int top = (unsigned int)(p + n - gRegion.base);
        gRegion.peak = top > gRegion.peak ? top : gRegion.peak;
        return p;
    }
    return 0;
}

/** Gives [@p p, @p p + @p n) back (merged with its neighbours). @return 0 when it is not the region's */
int RegionFree(char* p, unsigned int n)
{
    if (!gRegion.base || p < gRegion.base || p >= gRegion.base + kRegionSize)
        return 0;
    const unsigned int off = (unsigned int)(p - gRegion.base);
    int i = 0;
    while (i < gRegion.nfree && gRegion.freeOff[i] < off)
        i++;
    if (i > 0 && gRegion.freeOff[i - 1] + gRegion.freeLen[i - 1] == off) {
        gRegion.freeLen[i - 1] += n;        // (after the span before)
        if (i < gRegion.nfree && off + n == gRegion.freeOff[i]) {
            gRegion.freeLen[i - 1] += gRegion.freeLen[i];
            memmove(&gRegion.freeOff[i], &gRegion.freeOff[i + 1], (gRegion.nfree - i - 1) * sizeof(unsigned int));
            memmove(&gRegion.freeLen[i], &gRegion.freeLen[i + 1], (gRegion.nfree - i - 1) * sizeof(unsigned int));
            gRegion.nfree--;
        }
    } else if (i < gRegion.nfree && off + n == gRegion.freeOff[i]) {
        gRegion.freeOff[i] = off;           // (before the span after)
        gRegion.freeLen[i] += n;
    } else if (gRegion.nfree < kMaxFree) {
        memmove(&gRegion.freeOff[i + 1], &gRegion.freeOff[i], (gRegion.nfree - i) * sizeof(unsigned int));
        memmove(&gRegion.freeLen[i + 1], &gRegion.freeLen[i], (gRegion.nfree - i) * sizeof(unsigned int));
        gRegion.freeOff[i] = off;
        gRegion.freeLen[i] = n;
        gRegion.nfree++;
    }                                       // (more spans than kMaxFree: the bytes stay used)
    return 1;
}

}  // namespace

extern "C" void* PlatHostObjectAlloc(unsigned int size, unsigned int ps2Size, const char* tag, unsigned int flags)
{
    const unsigned int whole = (unsigned int)((sizeof(sHostObject) + kAlign + size + kAlign - 1) & ~(kAlign - 1));
    RegionReserve();
    char* raw = RegionAlloc(whole);         // round K12b: at a fixed address (the same in every process)
    if (!raw) {
        static int logged;
        if (!logged++)
            HostLog("mem", "host object %s: %s: from the host heap (its address is this process's)", tag,
                    gRegion.base ? "the host object region is full" : "no host object region (its address is taken)");
        raw = (char*)malloc(whole);
    }
    if (!raw)
        HostFatal("mem", "host object %s: out of host memory (%u bytes)", tag, size);
    char* object = (char*)(((unsigned long)raw + sizeof(sHostObject) + kAlign - 1) & ~(unsigned long)(kAlign - 1));
    sHostObject* h = (sHostObject*)object - 1;
    memset(h, 0, sizeof(sHostObject) + size);
    PlatAllocFill(object, (int)size, 0);    // SSX3_ALLOC_FILL (a test option): the pattern instead of zeros
    h->raw = raw;
    if (ps2Size) {
        h->standIn = cMemMan_alloc((int)ps2Size, tag, flags, 0);
        if (!h->standIn)
            HostFatal("mem", "host object %s: the game heap has no %u bytes for its stand-in", tag, ps2Size);
    }
    h->size = size;
    h->whole = whole;
    h->tag = tag;
    h->next = gObjects;
    gObjects = h;
    return h + 1;
}

extern "C" int PlatHostObjectFree(void* object)
{
    for (sHostObject** at = &gObjects; *at; at = &(*at)->next) {
        sHostObject* h = *at;
        if (h + 1 != object)
            continue;
        *at = h->next;
        if (h->standIn)
            cMemMan_free(h->standIn);
        if (!RegionFree((char*)h->raw, h->whole))
            free(h->raw);
        return 1;
    }
    return 0;
}

/** The arena dump's list (mem.c): "hostobj ADDRESS SIZE STANDIN TAG" per live object. */
extern "C" void PlatHostObjectList(FILE* f)
{
    for (sHostObject* h = gObjects; h; h = h->next)
        fprintf(f, "hostobj %#x %#x %#x %s\n", (unsigned int)(unsigned long)(h + 1), h->size,
                (unsigned int)(unsigned long)h->standIn, h->tag);
}

/**
 * Round K12b (pc/net/snapjoin.cpp): the live host objects' byte ranges into @p r (at most @p max). @return how many
 */
extern "C" int PlatHostObjectRanges(unsigned int (*r)[2], int max)
{
    int n = 0;
    for (sHostObject* h = gObjects; h && n < max; h = h->next, n++) {
        r[n][0] = (unsigned int)(unsigned long)(h + 1);
        r[n][1] = r[n][0] + h->size;
    }
    return n;
}

extern "C" int PlatHostObjectTable(struct PlatHostObject* out, int max)
{
    int n = 0, i;
    for (sHostObject* h = gObjects; h; h = h->next)
        n++;
    i = n;
    for (sHostObject* h = gObjects; h; h = h->next)
        if (--i < max) {
            out[i].at = (unsigned int)(unsigned long)(h + 1);
            out[i].size = h->size;
            out[i].standIn = (unsigned int)(unsigned long)h->standIn;
            out[i].tag = h->tag;
        }
    return n;
}

extern "C" void PlatHostObjectStandIn(unsigned int at, unsigned int standIn)
{
    for (sHostObject* h = gObjects; h; h = h->next)
        if ((unsigned int)(unsigned long)(h + 1) == at)
            h->standIn = (void*)(unsigned long)standIn;
}
