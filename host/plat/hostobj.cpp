// Host platform layer: host objects that stand in for the PS2's game-heap objects (arena.h, PlatHostObjectAlloc;
// notes/online/ROLLBACK_HOST.md). The host's renderer, terrain and pad objects keep host state (host-heap pointers,
// D3D / SDL handles, caches, counters) that a rollback restoring the arena must not revert, so they live in the host
// heap; the game's heap still gets a block of the PS2 object's size at the same point, so the arena's allocations do
// not depend on the back end. Each object carries a header (its stand-in block, size, tag) and is listed for the
// arena dump. Called from the EE threads only (one runs at a time: the baton), so no lock.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "arena.h"
#include "hostlog.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
void cMemMan_free(void* p);

namespace {

/** The header right before each host object (the object 64-byte aligned, as the game's heap would align it). */
struct sHostObject {
    sHostObject* next;
    void* standIn;              ///< the PS2-sized block in the game's heap, or 0
    unsigned int size;
    const char* tag;
    void* raw;                  ///< the malloc block holding header and object
};

const unsigned int kAlign = 64;

sHostObject* gObjects;          ///< the live ones, newest first

}  // namespace

extern "C" void* PlatHostObjectAlloc(unsigned int size, unsigned int ps2Size, const char* tag, unsigned int flags)
{
    char* raw = (char*)malloc(sizeof(sHostObject) + kAlign + size);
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
