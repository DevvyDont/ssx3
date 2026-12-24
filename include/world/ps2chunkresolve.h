#ifndef WORLD_PS2CHUNKRESOLVE_H
#define WORLD_PS2CHUNKRESOLVE_H
#pragma interface

// cPS2ChunkResolve: the PS2 chunk resolver - the only cChunkResolve the game creates. On top of the base's pointer
// fix-ups it resolves whole streamed chunks by type (resolve / unresolve: textures through the graphics manager, models,
// instances, lights, ...) and patches models' and instances' DMA chains for VU1 (resolveModel -> cPS2ChunkResolve_resolveModelDma ..
// cPS2ChunkResolve_patchSubMeshChain, resolveInstance -> cPS2ChunkResolve_resolveInstanceDma / cPS2ChunkResolve_patchInstanceChain). One instance in cWorldCache::mp_ChunkResolve.
// EA's source: d:/ssx/code/source/world/ps2chunkresolve.cpp (preview assert path); retail code is in the decomp's unit
// world/ps2chunkresolve.cpp (0x003AADE8 .. 0x003AC7C4).
// Size 0x14: [R] cChunkResolve_construct (called by cWorldCache_init) does cMemMan_alloc(0x14, "cPS2ChunkResolve"),
// runs cChunkResolve_cChunkResolve and stores cPS2ChunkResolve_vtbl (0x00495090, 22 slots) at 0x8.
// Base cChunkResolve (world/chunkresolve.h, 0xC: mp_World, m_pDummyCollideRecord, vptr). Vtable slots it overrides:
// 1 destructor, 2 init, 3 resolve, 4 unresolve, 5 resolveModel, 13 resolveInstance (the rest are cChunkResolve's; see
// world/chunkresolve.h).
//
// A real C++ class (`#pragma interface`; the equate after it binds g++'s vtable name to the retail table).
// Tags: [R] cChunkResolve_construct, cPS2ChunkResolve_init (its only initialiser) and the destructor; [P] layout_xlate:
// the preview's paired methods (slots 3 and 4, the destructor) use 0x8, 0xC and 0x10 at the same offsets (no accessors); [U] how retail code uses the field; [O] SSX On Tour's DWARF: class
// cPspChunkResolve (the PSP counterpart, size 0x14: mp_Nash at 0xC, m_iNumImages at 0x10; init(Nash* pNash)).

#include "layout.h"
#include "vtable.h"
#include "world/chunkresolve.h"
#include "common.h"

struct cWorld;
struct tCollideRecord;

struct tInstanceRecord;
struct tModelRecord;

struct cList;

struct cPS2ChunkResolve : cChunkResolve {
    // inherited from cChunkResolve (world/chunkresolve.h, 0x000-0x00B): mp_World ([R] init stores its third argument;
    // [U] resolveModel / resolveInstance read it), m_pDummyCollideRecord ([U] resolveInstance stores it in each
    // instance record, +0x88), the vptr (0x008: [R] cChunkResolve_construct / the destructor store
    // cPS2ChunkResolve_vtbl / cChunkResolve_vtbl; [U] resolve / unresolve / resolveModel call through it)
    Nash* mp_Nash;                          // 0x00C [O] cPspChunkResolve::mp_Nash; [R] init stores its second argument;
                                            //       [P] 0xC in the preview's slots 3/4; [U] resolve / unresolve read it
    int m_iNumImages;                       // 0x010 [O] cPspChunkResolve::m_iNumImages; [R] init stores the short at +0x2A of
                                            //       **(void***)pWorld (lh, then sw); [U] resolve / unresolve add it to texture
                                            //       ids (lw; one resolve path reads only the low half, lhu)

    // [R] cChunkResolve_construct inlines it: the base constructor (out of line), then cPS2ChunkResolve_vtbl.
    cPS2ChunkResolve() {}

    // The cChunkResolve virtuals it overrides (cPS2ChunkResolve_vtbl slots 1-5 and 13).
    virtual ~cPS2ChunkResolve();
    virtual void init(Nash* pNash) __asm__("cPS2ChunkResolve_init");
    virtual void* resolve(int msg, unsigned int RID, char* obj) __asm__("cPS2ChunkResolve_resolve");
    virtual void* unresolve(unsigned int msg, unsigned int resourceId, char* data)
        __asm__("cPS2ChunkResolve_unresolve");
    virtual int resolveModel(tModelRecord* pModel) __asm__("cPS2ChunkResolve_resolveModel");
    virtual int resolveInstance(tInstanceRecord* pInstance) __asm__("cPS2ChunkResolve_resolveInstance");

    // Methods bound to their retail symbols by asm labels.
    void purge() __asm__("cPS2ChunkResolve_purge__FPv");
    int resolveModelDma(tModelRecord* model) __asm__("cPS2ChunkResolve_resolveModelDma");
    int fixupModelMeshes(tModelRecord* list) __asm__("cPS2ChunkResolve_fixupModelMeshes");
    int fixupMesh(void* vitem, void* list) __asm__("cPS2ChunkResolve_fixupMesh");
    int resolveInstanceDma(tInstanceRecord* instance) __asm__("cPS2ChunkResolve_resolveInstanceDma");
    void* patchInstanceChain(tInstanceRecord* instance, tModelRecord* list, void* cur)
        __asm__("cPS2ChunkResolve_patchInstanceChain");
    int patchSubMeshChain(char* obj, char* ctx, int index) __asm__("cPS2ChunkResolve_patchSubMeshChain");

    static int64_t mscal2270Packet[2] __asm__("cPS2ChunkResolve_mscal2270Packet");
    static int64_t mscal22C8Packet[2] __asm__("cPS2ChunkResolve_mscal22C8Packet");
    static int64_t mscal2400Packet[2] __asm__("cPS2ChunkResolve_mscal2400Packet");
};
CHECK_OFFSET(cPS2ChunkResolve, mp_Nash, 0xC);
CHECK_OFFSET(cPS2ChunkResolve, m_iNumImages, 0x10);
CHECK_SIZE(cPS2ChunkResolve, 0x14);
RETAIL_VTABLE_ALIAS("_vt$16cPS2ChunkResolve", "cPS2ChunkResolve_vtbl")

#endif /* WORLD_PS2CHUNKRESOLVE_H */
