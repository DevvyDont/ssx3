#ifndef WORLD_CHUNKRESOLVE_H
#define WORLD_CHUNKRESOLVE_H
#pragma interface

// cChunkResolve: fixes up streamed world chunks after loading: turns the offsets in model / mesh / material /
// animation / instance / particle / spline / collision / halo / light records into pointers (the resolve* virtuals).
// Abstract-ish base of cPS2ChunkResolve (the only class instantiated: cChunkResolve_construct, called by
// cWorldCache_init, does cMemMan_alloc(0x14, "cPS2ChunkResolve"), runs cChunkResolve_cChunkResolve and stores
// cPS2ChunkResolve_vtbl at +0x8; cWorldCache::mp_ChunkResolve keeps it).
//
// Size 0xC: [R] the constructor stores the vptr at 0x8, after the two data words, and cPS2ChunkResolve's own members
// start at 0xC (its init / resolve / unresolve use 0xC and 0x10; 0x14 allocated) - the same as On Tour's size 0xC.
// No base class; the class declares the virtuals, so g++ 2.95 puts the vptr after its data (0x8).
// EA's source: d:/ssx/code/source/world/chunkresolve.cpp (cPS2ChunkResolve: world/ps2chunkresolve.cpp), both in the
// preview's strings. Retail methods: unit world/chunkresolve 0x003AA2F0-0x003AADE4 and unit world/all_in_one_world
// (cChunkResolve__cChunkResolve, cChunkResolve_resolveMeshContext__FPv).
//
// Vtable cChunkResolve_vtbl (0x00495150, 22 slots, On Tour's method order): 1 dtor, 2-4 init / resolve / unresolve
// (the shared empty stub func_00411530), 5 resolveModel, 6 resolveModelHeirarchy, 7 resolveMesh, 8 resolveMeshContext,
// 9 resolveMaterial, 10 resolveMaterialBlocks, 11 resolveAnimation, 12 resolveChannel, 13 resolveInstance,
// 14 resolveParticleModel, 15 resolveParticleModelHeirarchy, 16 resolveParticleMesh, 17 resolveParticleInstance,
// 18 resolveSpline, 19 resolveCollideModel, 20 resolveHalo, 21 resolveLight, 22 unresolveLight.
//
// Real C++ classes (`#pragma interface`; the vtable equates after each class bind g++'s vtable names to the retail
// tables). The destructor is inline: cPS2ChunkResolve's destructor inlines it (retail stores cChunkResolve_vtbl last,
// no call), and its out-of-line copy cChunkResolve__cChunkResolve (world/all_in_one_world) is written as a C function.
// Member names and types are EA's, from SSX On Tour's PSP DWARF ([O] class cChunkResolve, same offsets).

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"                      // __builtin_delete (the destructors' delete)

struct cWorld;
struct Nash;                                // the world's nash cell tree / stream (On Tour Nash)
struct tCollideRecord;      // retail: 0x130 bytes (the ctor MEM_fill's the static dummy record)

struct tAnimRecord;
struct tChannelRecord;
struct tCollideModelRecord;
struct tHaloRecord;
struct tInstanceRecord;
struct tLightRecord;
struct tMaterialRecord;
struct tMeshContextRecord;
struct tMeshRecord;
struct tModelRecord;
struct tParticleInstanceRecord;
struct tParticleMeshRecord;
struct tParticleModelRecord;
struct tSplineRecord;

struct cChunkResolve {
    cWorld* mp_World;                       // 0x0 [O]; [R] the ctor zeroes it; [U] cPS2ChunkResolve_init stores it;
                                            //     resolveInstance / resolveMaterialBlocks / resolveParticleInstance
                                            //     read it
    tCollideRecord* m_pDummyCollideRecord;  // 0x4 [O]; [R] the ctor points it at the static cChunkResolve_cChunkResolve_colliderecord and
                                            //     initialises that record (0x130 bytes); [U]
                                            //       cPS2ChunkResolve_resolveInstance
                                            //     stores it in each instance record (+0x88)
    // vptr at 0x8: [R] the ctor / dtor store cChunkResolve_vtbl, cChunkResolve_construct cPS2ChunkResolve_vtbl; [U]
    // resolveModel, resolveModelHeirarchy, resolveMesh, resolveAnimation and the particle resolvers call through it

    // A streamed record's offset or index field that points nowhere, before the fix-up (name ours): [U]
    // resolveModelHeirarchy (a mesh matrix: the identity), resolveMaterial (no texture flip table), resolveSpline (no
    // previous / next segment) and resolveCollideModel (no data, list or sphere trees) turn it into 0 or a default.
    enum { kNullOffset = -1 };

    cChunkResolve() __asm__("cChunkResolve_cChunkResolve");

    // The virtuals, in retail slot order (cChunkResolve_vtbl; init / resolve / unresolve are __pure_virtual there).
    virtual ~cChunkResolve() {}
    virtual void init(Nash* pNash) = 0;
    virtual void* resolve(int msg, unsigned int RID, char* obj) = 0;
    virtual void* unresolve(unsigned int msg, unsigned int resourceId, char* data) = 0;
    virtual int resolveModel(tModelRecord* pModel) __asm__("cChunkResolve_resolveModel");
    virtual int resolveModelHeirarchy(tModelRecord* pModel) __asm__("cChunkResolve_resolveModelHeirarchy");
    virtual int resolveMesh(tMeshRecord* pMesh, int base) __asm__("cChunkResolve_resolveMesh");
    virtual int resolveMeshContext(tMeshContextRecord* pContext, int base)
        __asm__("cChunkResolve_resolveMeshContext__FPv");
    virtual int resolveMaterial(tMaterialRecord* pMaterial) __asm__("cChunkResolve_resolveMaterial");
    virtual int resolveMaterialBlocks(int n, int* data) __asm__("cChunkResolve_resolveMaterialBlocks");
    virtual int resolveAnimation(tAnimRecord* pAnimation, int base) __asm__("cChunkResolve_resolveAnimation");
    virtual int resolveChannel(tChannelRecord* pChannel, int pBase) __asm__("cChunkResolve_resolveChannel");
    virtual int resolveInstance(tInstanceRecord* node) __asm__("cChunkResolve_resolveInstance");
    virtual int resolveParticleModel(tParticleModelRecord* pModel) __asm__("cChunkResolve_resolveParticleModel");
    virtual int resolveParticleModelHeirarchy(tParticleModelRecord* pModel)
        __asm__("cChunkResolve_resolveParticleModelHeirarchy");
    virtual int resolveParticleMesh(tParticleMeshRecord* pMesh) __asm__("cChunkResolve_resolveParticleMesh");
    virtual int resolveParticleInstance(tParticleInstanceRecord* pInstance)
        __asm__("cChunkResolve_resolveParticleInstance");
    virtual int resolveSpline(tSplineRecord* list) __asm__("cChunkResolve_resolveSpline");
    virtual int resolveCollideModel(unsigned int RID, tCollideModelRecord* pCollideModel)
        __asm__("cChunkResolve_resolveCollideModel");
    virtual int resolveHalo(tHaloRecord* obj) __asm__("cChunkResolve_resolveHalo");
    virtual bool resolveLight(tLightRecord* obj) __asm__("cChunkResolve_resolveLight");
    virtual bool unresolveLight(tLightRecord* pRTLight) __asm__("cChunkResolve_unresolveLight");

    // Methods bound to their retail symbols by asm labels.
    float calcMaxLightDistance(tLightRecord* light, float divisor) __asm__("cChunkResolve_calcMaxLightDistance");
};

CHECK_OFFSET(cChunkResolve, mp_World, 0x0);
CHECK_OFFSET(cChunkResolve, m_pDummyCollideRecord, 0x4);
CHECK_SIZE(cChunkResolve, 0xC);
RETAIL_VTABLE_ALIAS("_vt$13cChunkResolve", "cChunkResolve_vtbl")

extern void* cChunkResolve_vtbl[];

extern "C" void* cChunkResolve_construct();

#endif /* WORLD_CHUNKRESOLVE_H */
