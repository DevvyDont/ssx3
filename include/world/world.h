#ifndef WORLD_WORLD_H
#define WORLD_WORLD_H

// cWorld: the open mountain (one instance per loaded track). cGame::load allocates it as
// `cWorld::cWorld(operator new(0x18, "World"))` and stores it in cGame::World; the constructor also stores itself in
// the class static cWorld::m_pTheWorld (cWorld_m_pTheWorld; preview asserts "m_pTheWorld == 0" / "m_pTheWorld == this"), which
// over 100 retail functions read. The cWorld itself only owns three sub-objects; the streaming lives in cWorldCache
// (world/worldcache.h). No vtable, no base class. EA's source: d:/ssx/code/source/world/world.cpp (preview assert
// strings). Methods (world/world, 0x003A6688-0x003A6D50; names from On Tour's cWorld methods):
//   cWorld::cWorld, _$_6cWorld, cWorld::init, cWorld::resetMap, cWorld::update, cWorld::load,
//   cWorld::getWScriptHeaderId, cWorld::getNumGlobalScripts, cWorld::getGlobalScripts,
//   cWorld::getNumProcessScripts, cWorld::getProcessScripts, cWorld::getNumMissionScripts,
//   cWorld::getMissionScripts, cWorld::getSphereTreeInfo, cWorld::getPolyModelInfo,
//   cWorld_getWScriptScript. Not methods: isValidMap (a static .sdb section-name check: path, count,
//   names), tSphTreeList::getMeshTree and tPolyModelList::getMeshPolyModel (their first argument is a tPolyModelList / tSphTreeList).
//
// Size 0x18 [R] (the allocation; On Tour 0x18 with the same six members).
// A FLAT layout, like main/game.h. Member names are EA's, from SSX On Tour's PSP DWARF (class cWorld), placed by:
//   [R] retail's constructor cWorld::cWorld (allocation tags "cWorldCache", "cWScriptCache", "cWorldPainterMan");
//   [U] how retail code uses the field;
//   [O] On Tour's member order, where the fields on both sides are placed by [R] or [U].

#include "layout.h"
#include "world/worldcache.h"
#include "bx/memory.h"

struct cWScriptCache;
struct tWScriptGlobalData;
struct tWScriptMissionData;
struct tWScriptProcessData;
struct cWorldPainterMan;
struct tPolyModelList;
struct tSphTreeList;
struct tWorldSectionScan;


struct tInstanceRecord;
struct cWorld;


// The one world (On Tour: cWorld::m_pTheWorld): cWorld::cWorld stores this, the destructor clears it.
extern cWorld* cWorld_m_pTheWorld;

struct cBXNash;

struct cWorld {
    cWorldCache* m_pWorldCache;          // 0x00 [O]; [R] cWorldCache::cWorldCache(cMemMan_alloc(0x1C00,
                                         //       "cWorldCache"));
                                         //      [U] update/load/resetMap; ~110 functions read m_pTheWorld->m_pWorldCache
    cWScriptCache* m_pWScriptCache;      // 0x04 [O]; [R] cWScriptCache::cWScriptCache(cMemMan_alloc(0x10,
                                         //      "cWScriptCache"), this); [U] the script getters (cWorld::getWScriptHeaderId ...)
    cWorldPainterMan* m_pWorldPainterMan; // 0x08 [O]; [R] cWorldPainterMan::cWorldPainterMan(cMemMan_alloc(8,
                                         //      "cWorldPainterMan")); [U] load sizes it per section (cWorldPainterMan::init)
    char* m_pDataMaster;                 // 0x0C [O] alone: no retail code reads or writes it (the ctor leaves it)
    tSphTreeList* m_pSphTrees;           // 0x10 [O]; [R] ctor = 0
    tPolyModelList* m_pPolyModels;       // 0x14 [O]; [R] ctor = 0

    // Methods bound to their retail symbols by asm labels.
    void init();
    void resetMap();
    void load(const char* name, cBXNash* nash);
    unsigned int getWScriptHeaderId(const tInstanceRecord* inst, int entry) const;    // a tResourceID
    int getNumGlobalScripts(unsigned int i) const;
    const tWScriptGlobalData* getGlobalScripts(unsigned int i) const;
    int getNumProcessScripts(unsigned int i) const;
    const tWScriptProcessData* getProcessScripts(unsigned int i) const;
    int getNumMissionScripts(unsigned int i) const;
    const tWScriptMissionData* getMissionScripts(unsigned int i) const;
    const char* getWScriptScript(const tResourceID& scriptId) const __asm__("cWorld_getWScriptScript");
    void update();
    tSphTreeList* getSphereTreeInfo(const tInstanceRecord* instance);
    tPolyModelList* getPolyModelInfo(const tInstanceRecord* instance);

    // Constructor (bound to its retail symbol) / destructor (g++ 2.95 names it _$_<n>cX).
    cWorld();
    ~cWorld();
    static void operator delete(void* p) { operator_delete((int*)p); }

    static cWorld* getTheWorld() { return cWorld_m_pTheWorld; }
    // The places the world is loaded around, one for each view (eStreamFocusID).
    void enableStreamFocus(int id, bool enable) { m_pWorldCache->m_WorldView.m_StreamFocus[id].m_bActive = enable; }
    void setStreamFocus(int id, const t4Vector& pos, float radius)
    {
        m_pWorldCache->m_WorldView.setFocus(id, pos, radius);
    }
    void getTestStreamFocus(int id, t4Vector& pos, float& radius)
    {
        m_pWorldCache->m_WorldView.getTestFocus(id, pos, radius);
    }
    // The loaded record a resource id names, or 0 ([O] these names; the ids are taken by value).
    tInstanceRecord* getInstanceResource(tResourceID RID) { return m_pWorldCache->getInstance(RID); }
    tMaterialRecord* getMaterialResource(tResourceID RID) { return m_pWorldCache->getMaterial(RID); }
    tCollideModelRecord* getCollideModelResource(tResourceID RID) { return m_pWorldCache->getCollideModel(RID); }
    tModelRecord* getModelResource(tResourceID RID) { return m_pWorldCache->getModel(RID); }
    tParticleModelRecord* getParticleModelResource(tResourceID RID) { return m_pWorldCache->getParticleModel(RID); }
    tPatchRecord* getPatchResource(tResourceID RID) { return m_pWorldCache->getPatch(RID); }
    tSplineRecord* getSplineResource(tResourceID RID) { return m_pWorldCache->getSpline(RID); }
};

CHECK_OFFSET(cWorld, m_pWorldCache, 0x00);
CHECK_OFFSET(cWorld, m_pWScriptCache, 0x04);
CHECK_OFFSET(cWorld, m_pWorldPainterMan, 0x08);
CHECK_OFFSET(cWorld, m_pDataMaster, 0x0C);
CHECK_OFFSET(cWorld, m_pSphTrees, 0x10);
CHECK_OFFSET(cWorld, m_pPolyModels, 0x14);
CHECK_SIZE(cWorld, 0x18);

extern "C" bool isValidMap(const char* path, int n, tWorldSectionScan* names);

#endif /* WORLD_WORLD_H */
