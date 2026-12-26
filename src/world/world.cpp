#include "common.h"
#include "world/instancerecord.h"
#include "bx/bxstring.h"
#include "fe/debugfe.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#include "vtable.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "world/worldview.h"
#include "object/rollermodifier.h"
#include "worldpainter/worldpainterman.h"
#include "wscript/wscriptcache.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "libc.h"
//100%
INCLUDE_ASM("world/world", __6cWorld);
#ifdef SKIP_ASM
/**
 * Constructs the world and makes it the current one (cWorld_m_pTheWorld).
 *
 * Creates the world cache, the world-script cache and the world painter manager, clears the sphere-tree and
 * poly-model lists and sets up the sphere-tree cache (SphereTree::initCache(10, 4, 2, 5)).
 */
cWorld::cWorld()
{
    cWorld_m_pTheWorld = this;
    m_pWorldCache = new ("cWorldCache", 0, 0) cWorldCache;
    m_pWScriptCache = new ("cWScriptCache", 0, 0) cWScriptCache(this);
    m_pWorldPainterMan = new ("cWorldPainterMan", 0, 0) cWorldPainterMan;
    m_pSphTrees = 0;
    m_pPolyModels = 0;
    SphereTree::initCache(10, 4, 2, 5);
}
#endif

//100%
INCLUDE_ASM("world/world", _$_6cWorld);
#ifdef SKIP_ASM
/**
 * Destroys the world: the graphics manager purges its mesh data, then the caches and the world painter manager are
 * deleted.
 *
 * Also calls SphereTree::purgeCache() and clears cWorld_m_pTheWorld.
 */
cWorld::~cWorld()
{
    cPS2GraphicsMan* obj = cGraphicsMan_TheGraphicsMan;
    obj->PurgeMeshData();
    delete m_pWorldCache;
    delete m_pWScriptCache;
    delete m_pWorldPainterMan;
    SphereTree::purgeCache();
    cWorld_m_pTheWorld = 0;
}
#endif

extern "C" void resetMap__6cWorld(cWorld*);

//100%
INCLUDE_ASM("world/world", init__6cWorld);
#ifdef SKIP_ASM
/**
 * Initialises the world by resetting its map with cWorld::resetMap().
 */
void cWorld::init()
{
    resetMap();
}
#endif

//100%
INCLUDE_ASM("world/world", resetMap__6cWorld);
#ifdef SKIP_ASM
struct cWorldView;

struct sWRMEntry {
    unsigned int lo : 8;
    unsigned int ptr : 24;
};

struct sWRMTable {
    char pad00[0x1C];
    sWRMEntry* entries;
};

struct sWRMSection {
    char pad00[0x26];
    short count;
    char pad28[0x30];
};

struct sWRMMap {
    char pad00[0x14];
    sWRMSection* sections;
};

struct sWRMWorld {
    sWRMMap* map;
    int f04;
    sWRMTable** tables;
    int f0C;
    char view[4];
};

/**
 * Resets the state flags of every object in the loaded world sections.
 *
 * For each loaded section of the world view, looks up each of its instances by handle (object index << 8 | section
 * index) and rewrites the instance's m_iFlags: the low half is replaced by the high half, probably the initial
 * state, and bit 1 (value 2) is set. cInstanceNode::loseFocus applies the same change to one instance.
 *
 */
void cWorld::resetMap()
{
    sWRMWorld** self = (sWRMWorld**)this;
    unsigned int ref = 0xFFFFFFFF;
    unsigned int i;
    for (i = 0; i < (unsigned int)((cWorldView*)(*self)->view)->getNumSections(); i++) {
        if (((cWorldView*)(*self)->view)->isSectionLoaded(i)) {
            int n = (*self)->map->sections[i].count;
            unsigned int slotIndex = i & 0xFF;
            ref = (int)ref & ~0xFF;
            ref |= slotIndex;
            int j;
            for (j = 0; j < n; j++) {
                ref = (ref & 0xFF) | (j << 8);
                tInstanceRecord* mapObj = getInstanceResource(ref);
                if (mapObj) {
                    int highBits = mapObj->m_iFlags & 0xFFFF0000;
                    mapObj->m_iFlags = highBits | (highBits >> 16) | 2;
                }
            }
        }
    }
}
#endif

extern "C" void update__11cWorldCache(int);

//100%
INCLUDE_ASM("world/world", update__6cWorld);
#ifdef SKIP_ASM
/**
 * Runs the world's per-frame streaming update.
 *
 * Calls cWorldCache::update on the cache at +0x0 and returns its result.
 */
void cWorld::update()
{
    update__11cWorldCache(*(int*)this);
}
#endif

//100%
INCLUDE_ASM("world/world", isValidMap);
#ifdef SKIP_ASM
struct cBXString;
extern "C" void* FILE_loadz(const char* name, int flags);



/**
 * Checks which of @p n section names exist in a track's .sdb section table.
 *
 * Loads the file named str_bar_e + @p path + str_sdb with FILE_loadz. When it loaded and its cookie's first halfword is
 * tStreamDataHeader::kCookie (0x3800), each name is upper-cased and compared (strcmp) with the m_uiNumSections section
 * records (tBxSection, after the 0x50-byte tStreamDataHeader); a found name gets its flag set (names[i].bFound = 1,
 * else 0). The file is freed afterwards. When the file is missing or has the wrong cookie the flags are left untouched.
 * Called by cTrackFileMan::scanLocations' helpers (cTrackFileMan::checkLocation, cTrackFileMan::checkLocation1).
 *
 * @param path  the track's base name
 * @param n  how many names to check
 * @param names  the names, each with a found flag
 * @return 1 when at least one name was found, else 0
 */
extern "C" bool isValidMap(const char* path, int n, tWorldSectionScan* names)
{
    tStreamDataHeader* data;
    int ret;
    data = (tStreamDataHeader*)FILE_loadz(("|" + cBXString(path) + ".sdb").Str, 0x3000000);
    ret = data && *(unsigned short*)data->m_cCookie == tStreamDataHeader::kCookie;
    if (ret)
    {
        int i;
        // ORIGINAL-PTR: m_pSection is a pointer in the loaded .sdb file (On Tour tStreamDataHeader); like
        // cWorldCache::init this fixes it up to the section records that follow the 0x50-byte header
        data->m_pSection = (tBxSection*)((char*)data + 0x50);
        ret = 0;
        for (i = 0; i < n; i++)
        {
            unsigned int j;
            names[i].bFound = 0;
            cBXString upperName((char*)names[i].sectionName);
            upperName.makeUpper();
            for (j = 0; j < data->m_uiNumSections; j++)
            {
                if (strcmp(data->m_pSection[j].m_sSectionName, upperName.Str) == 0)
                {
                    names[i].bFound = ret = 1;
                    break;
                }
            }
        }
    }
    if (data)
        cMemMan_free(data);
    return ret;
}
#endif

//100%
INCLUDE_ASM("world/world", load__6cWorldPCcP7cBXNash);
#ifdef SKIP_ASM
extern "C" void init__11cWorldCachePCcP4Nash(void* cache, const char* name, cBXNash* nash);

/**
 * Loads a world: resets and initialises the world cache, then sizes the script cache and the world painter
 * for its sections.
 *
 * A cBXString copy of the name is made and destroyed without being used.
 *
 * @param name  the world's base file name (On Tour base)
 * @param nash  the Nash collision grid to use (On Tour nash::Nash*)
 */
void cWorld::load(const char* name, cBXNash* nash)
{
    cBXString nameStr(name);
    m_pWorldCache->reset();
    init__11cWorldCachePCcP4Nash(m_pWorldCache, name, nash);
    m_pWScriptCache->init(m_pWorldCache->m_WorldView.getNumSections());
    m_pWorldPainterMan->init(m_pWorldCache->m_WorldView.getNumSections());
}
#endif

//100%
INCLUDE_ASM("world/world", getWScriptHeaderId__C6cWorldPC15tInstanceRecordi);
#ifdef SKIP_ASM
struct cWorld_getWScriptHeaderId_sEntry {
    short type;
    char pad2[6];
    void* data;
};

struct cWorld_getWScriptHeaderId_sTable {
    char pad[4];
    cWorld_getWScriptHeaderId_sEntry* entries;
};

extern "C" int getWScriptHeaderId__C18cWScriptCacheEntryPC15tInstanceRecordi(cWorld_getWScriptHeaderId_sEntry* e, const void* obj, int i);

/**
 * Returns the resource id of one of an instance's world-script headers, from the script cache of the
 * instance's section (+0x78).
 *
 * @param obj  the instance (On Tour const tInstanceRecord*)
 * @param i    which script entry
 * @return the header's resource id (On Tour tResourceID)
 */
int cWorld::getWScriptHeaderId(const tInstanceRecord* obj, int i) const
{
    return getWScriptHeaderId__C18cWScriptCacheEntryPC15tInstanceRecordi(&((cWorld_getWScriptHeaderId_sTable*)m_pWScriptCache)->entries[*(unsigned char*)&obj->m_RID], obj, i);
}
#endif

//100%
INCLUDE_ASM("world/world", getNumGlobalScripts__C6cWorldUi);
#ifdef SKIP_ASM
struct cWorld_getNumGlobalScripts_sEntry {
    short type;
    char pad2[6];
    void* data;
};

struct cWorld_getNumGlobalScripts_sTable {
    char pad[4];
    cWorld_getNumGlobalScripts_sEntry* entries;
};

extern "C" int getNumGlobalScripts__C18cWScriptCacheEntry(cWorld_getNumGlobalScripts_sEntry* e);

/**
 * Returns how many global world scripts a section has.
 *
 * @param i  section id
 * @return the number of global scripts
 */
int cWorld::getNumGlobalScripts(unsigned int i) const
{
    return getNumGlobalScripts__C18cWScriptCacheEntry(&((cWorld_getNumGlobalScripts_sTable*)m_pWScriptCache)->entries[i]);
}
#endif

//100%
INCLUDE_ASM("world/world", getGlobalScripts__C6cWorldUi);
#ifdef SKIP_ASM
extern "C" int getGlobalScripts__C18cWScriptCacheEntry(cWorld_getNumGlobalScripts_sEntry* e);

/**
 * Returns a section's global world scripts.
 *
 * @param i  section id
 * @return the global script records (On Tour const tWScriptGlobalData*)
 */
int cWorld::getGlobalScripts(unsigned int i) const
{
    return getGlobalScripts__C18cWScriptCacheEntry(&((cWorld_getNumGlobalScripts_sTable*)m_pWScriptCache)->entries[i]);
}
#endif

//100%
INCLUDE_ASM("world/world", getNumProcessScripts__C6cWorldUi);
#ifdef SKIP_ASM
extern "C" int getNumProcessScripts__C18cWScriptCacheEntry(cWorld_getNumGlobalScripts_sEntry* e);

/**
 * Returns how many process scripts a world-script cache entry holds.
 *
 * @param i  index into the world-script cache's entries
 * @return the entry data's count at offset 0x28, or 0 when the entry's state is not 3 (probably loaded) or it has
 *         no data
 */
int cWorld::getNumProcessScripts(unsigned int i) const
{
    return getNumProcessScripts__C18cWScriptCacheEntry(&((cWorld_getNumGlobalScripts_sTable*)m_pWScriptCache)->entries[i]);
}
#endif

//100%
INCLUDE_ASM("world/world", getProcessScripts__C6cWorldUi);
#ifdef SKIP_ASM
extern "C" int getProcessScripts__C18cWScriptCacheEntry(cWorld_getNumGlobalScripts_sEntry* e);

/**
 * Returns the process-script list of a world-script cache entry.
 *
 * @param i  index into the world-script cache's entries
 * @return the entry data's word at offset 0x2C, or 0 when the entry's state is not 3 (probably loaded) or it has
 *         no data
 */
int cWorld::getProcessScripts(unsigned int i) const
{
    return getProcessScripts__C18cWScriptCacheEntry(&((cWorld_getNumGlobalScripts_sTable*)m_pWScriptCache)->entries[i]);
}
#endif

//100%
INCLUDE_ASM("world/world", getNumMissionScripts__C6cWorldUi);
#ifdef SKIP_ASM
extern "C" int getNumMissionScripts__C18cWScriptCacheEntry(cWorld_getNumGlobalScripts_sEntry* e);

/**
 * Returns how many mission scripts a section has.
 *
 * @param i  section id
 * @return the number of mission scripts
 */
int cWorld::getNumMissionScripts(unsigned int i) const
{
    return getNumMissionScripts__C18cWScriptCacheEntry(&((cWorld_getNumGlobalScripts_sTable*)m_pWScriptCache)->entries[i]);
}
#endif

//100%
INCLUDE_ASM("world/world", getMissionScripts__C6cWorldUi);
#ifdef SKIP_ASM
extern "C" int getMissionScripts__C18cWScriptCacheEntry(cWorld_getNumGlobalScripts_sEntry* e);

/**
 * Returns a section's mission scripts.
 *
 * @param i  section id
 * @return the mission script records (On Tour const tWScriptMissionData*)
 */
int cWorld::getMissionScripts(unsigned int i) const
{
    return getMissionScripts__C18cWScriptCacheEntry(&((cWorld_getNumGlobalScripts_sTable*)m_pWScriptCache)->entries[i]);
}
#endif

//100%
INCLUDE_ASM("world/world", getSphereTreeInfo__6cWorldPC15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Returns a world instance's sphere-tree list: m_pSphTreeList of the collide model (CollideModel) that the instance's
 * m_pCollideRecord links (cWScriptCacheEntry::resolve puts the model there).
 *
 * No null checks. The body is identical to cWorld::getPolyModelInfo's.
 *
 * @param instance  the tInstanceRecord
 * @return the list pointer
 */
int cWorld::getSphereTreeInfo(const tInstanceRecord* instance)
{
    return (int)instance->m_pCollideRecord->CollideModel->m_pSphTreeList;
}
#endif

//100%
INCLUDE_ASM("world/world", getPolyModelInfo__6cWorldPC15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Returns a world instance's poly-model list: m_pPolyModelList of the collide model (CollideModel) that the
 * instance's m_pCollideRecord links (cWScriptCacheEntry::resolve puts the model there).
 *
 * No null checks. The body is identical to cWorld::getSphereTreeInfo's; cRollerModifier::cRollerModifier (railmodifier) passes its result to
 * tSphTreeList::getMeshTree.
 *
 * @param instance  the tInstanceRecord
 * @return the list pointer
 */
int cWorld::getPolyModelInfo(const tInstanceRecord* instance)
{
    return (int)instance->m_pCollideRecord->CollideModel->m_pPolyModelList;
}
#endif

//100%
INCLUDE_ASM("world/world", getMeshTree__12tSphTreeListi);
#ifdef SKIP_ASM
/**
 * Returns the collision sphere tree of one mesh of a model.
 *
 * @param meshNum  mesh index (On Tour meshNum)
 * @return the tree at index @p meshNum of the array at +0x0 (0x140 bytes each)
 */
void* tSphTreeList::getMeshTree(int meshNum)
{
    return &MeshTree[meshNum];
}
#endif

//100%
INCLUDE_ASM("world/world", getMeshPolyModel__14tPolyModelListi);
#ifdef SKIP_ASM
/**
 * Returns the collision poly model of one mesh of a model.
 *
 * @param meshNum  mesh index (On Tour meshNum)
 * @return entry @p meshNum of MeshPolyModel
 */
int tPolyModelList::getMeshPolyModel(int meshNum)
{
    return (int)this->MeshPolyModel[meshNum];
}
#endif

//100%
INCLUDE_ASM("world/world", cWorld_getWScriptScript);
#ifdef SKIP_ASM
extern "C" int getWScriptScript__C18cWScriptCacheEntryUi(cWorld_getNumGlobalScripts_sEntry* e, unsigned int i);

/**
 * Returns the code of a world script given its resource id (low byte: section; the rest: index).
 *
 * @param handle  the script's resource id (On Tour const tResourceID&)
 * @return the script code (On Tour const char*)
 */
int cWorld::getWScriptScript(unsigned int* handle) const
{
    unsigned int packed = *handle;
    return getWScriptScript__C18cWScriptCacheEntryUi(&((cWorld_getNumGlobalScripts_sTable*)m_pWScriptCache)->entries[packed & 0xFF], packed >> 8);
}
#endif

