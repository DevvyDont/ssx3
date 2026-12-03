// Host platform layer: plat/gfx, the stream resolver's renderer hook (see chunkresolve.h).
// Never compiled by the PS2 build.

#include "chunkresolve.h"
#include "bezierman.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "placementnew.h"
#include "world/worldcache.h"
#include "world/patchrecord.h"
#pragma clang diagnostic pop

extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);

/**
 * cChunkResolve_construct (replaced): on the PS2 cMemMan_alloc(0x14, "cPS2ChunkResolve") and a cPS2ChunkResolve;
 * cWorldCache_init calls it and then init.
 */
extern "C" void* cChunkResolve_construct()
{
    void* mem = cMemMan_alloc((int)sizeof(cPCChunkResolve), "cPCChunkResolve", 0, 0);
    return new (mem) cPCChunkResolve;
}

/** The PS2 resolve, then the renderer's: a patch's grid is built from the resolved record. */
void* cPCChunkResolve::resolve(int msg, unsigned int RID, char* obj)
{
    void* r = cPS2ChunkResolve::resolve(msg, RID, obj);
    if (msg == kBxStreamData_Patch && cPCBezierMan::Active())
        cPCBezierMan::Active()->PatchResolved((const tPatchRecord*)obj);
    return r;
}

/** The renderer's unresolve (a patch's grid leaves the cache), then the PS2's. */
void* cPCChunkResolve::unresolve(unsigned int msg, unsigned int resourceId, char* data)
{
    if (msg == kBxStreamData_Patch && cPCBezierMan::Active())
        cPCBezierMan::Active()->PatchUnresolved((const tPatchRecord*)data);
    return cPS2ChunkResolve::unresolve(msg, resourceId, data);
}
