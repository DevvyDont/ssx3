// Host platform layer: plat/gfx, the stream resolver's renderer hook (round S2; notes/port/RENDERER3D.md §2).
// Never compiled by the PS2 build.
//
// cChunkResolve_construct (replaced, host/replaced_functions.txt) makes a cPCChunkResolve: the PS2 class (the pointer
// fixups the world and collision code read, the light-page id, the spatial lists; textures through AddTexture /
// RemoveTexture) plus the PC renderer's own conversion. resolve runs the PS2 body first, so the renderer sees the
// resolved record; unresolve tells the renderer first, then runs the PS2 body. Round S2 converts terrain patches
// (cPCBezierMan grids); S3 adds models and instances here.
#ifndef HOST_GFX_CHUNKRESOLVE_H
#define HOST_GFX_CHUNKRESOLVE_H

#ifndef SKIP_ASM
#define SKIP_ASM 1
#endif
#ifndef HOST
#define HOST 1
#endif
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "world/ps2chunkresolve.h"
#pragma clang diagnostic pop

struct cPCChunkResolve : cPS2ChunkResolve {
    cPCChunkResolve() {}
    virtual ~cPCChunkResolve() {}
    virtual void* resolve(int msg, unsigned int RID, char* obj);
    virtual void* unresolve(unsigned int msg, unsigned int resourceId, char* data);
};

#endif /* HOST_GFX_CHUNKRESOLVE_H */
