// Host platform layer: plat/gfx, the stream resolver's renderer hook (see chunkresolve.h).
// Never compiled by the PS2 build.

#include "chunkresolve.h"
#include "bezierman.h"
#include "modelcache.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "placementnew.h"
#include "world/worldcache.h"
#include "world/patchrecord.h"
#include "world/worldrecords.h"
#include "world/instancerecord.h"
#pragma clang diagnostic pop

#include "../plat/arena.h"         // PlatHostObjectAlloc (round N0E)

/**
 * cChunkResolve_construct (replaced): on the PS2 cMemMan_alloc(0x14, "cPS2ChunkResolve") and a cPS2ChunkResolve;
 * cWorldCache::init calls it and then init. Here a cPCChunkResolve in the host heap, with a 0x14-byte stand-in in the
 * game's (round N0E: PlatHostObjectAlloc).
 */
extern "C" void* cChunkResolve_construct()
{
    void* mem = PlatHostObjectAlloc(sizeof(cPCChunkResolve), 0x14, "cPS2ChunkResolve", 0);
    return new (mem) cPCChunkResolve;
}

/** The PS2 resolve, then the renderer's: a patch's grid, a model's mesh, an instance's colours (modelcache.h). */
void* cPCChunkResolve::resolve(int msg, unsigned int RID, char* obj)
{
    void* r = cPS2ChunkResolve::resolve(msg, RID, obj);
    if (msg == kBxStreamData_Patch && cPCBezierMan::Active())
        cPCBezierMan::Active()->PatchResolved((const tPatchRecord*)obj);
    else if (msg == kBxStreamData_Model)
        cPCModelCache::Get().ModelResolved((const tModelRecord*)obj);
    else if (msg == kBxStreamData_Instance)
        cPCModelCache::Get().InstanceResolved((const tInstanceRecord*)obj);
    return r;
}

/** The renderer's unresolve (a patch's grid, a model's mesh or an instance's colours leave the caches), then the
 *  PS2's. */
void* cPCChunkResolve::unresolve(unsigned int msg, unsigned int resourceId, char* data)
{
    if (msg == kBxStreamData_Patch && cPCBezierMan::Active())
        cPCBezierMan::Active()->PatchUnresolved((const tPatchRecord*)data);
    else if (msg == kBxStreamData_Model)
        cPCModelCache::Get().ModelUnresolved((const tModelRecord*)data);
    else if (msg == kBxStreamData_Instance)
        cPCModelCache::Get().InstanceUnresolved((const tInstanceRecord*)data);
    return cPS2ChunkResolve::unresolve(msg, resourceId, data);
}
