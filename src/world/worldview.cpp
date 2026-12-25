#include "common.h"
#include "minmax.h"
#include "vu0.h"
#include "bx/math3d.h"
#include "world/chunkresolve.h"
#include "bx/appman.h"
#include "render/ps2graphicsman.h"
#include "world/worldview.h"
#include "world/worldcache.h"
#include "pc_hook.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "libc.h"
#include "world/wscriptcache.h"
#include "eefpu.h"
#include "visualfx/lensfx.h"
#include "object/rollermodifier.h"
#include "sound/ssxaudio.h"
#include "util/list.h"
#include "world/ps2chunkresolve.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/ps2lightman.h"
#include "ai/ai.h"
#include "fe/hudradar.h"

#ifdef SKIP_ASM
extern "C" void update__10cWorldView(cWorldView* p);
#endif

//100%
INCLUDE_ASM("world/worldview", __10cWorldView);
#ifdef SKIP_ASM
/**
 * Constructs a world view by clearing its state.
 *
 * reset() zeroes the view's pointers, counters and its 64 section states, and puts both stream foci and the world
 * bound box at t4vect_Origin.
 */
cWorldView::cWorldView()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("world/worldview", _$_10cWorldView);
#ifdef SKIP_ASM
/**
 * Destroys a world view: purges it, then frees the object when asked to.
 */
cWorldView::~cWorldView()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("world/worldview", init__10cWorldViewP17tStreamDataHeaderP11cWorldCache);
#ifdef SKIP_ASM
/**
 * Sets the world view up over the stream-data header, turning the section, BSP-node and hull indices into
 * pointers in place.
 *
 * The section records follow the header, the BSP nodes follow them 16-aligned, and the hulls follow the nodes. Every
 * section's root index and every node's child and hull indices become pointers (a negative node index, none, becomes
 * 0), the section states are emptied, and the world's bounds are taken from the first section's root node.
 *
 * @param hdr  the stream-data header (On Tour tStreamDataHeader* pHeader)
 * @param cache  the world cache that owns the view (On Tour cWorldCache* pWorldCache)
 * @return true
 */
bool cWorldView::init(tStreamDataHeader* hdr, cWorldCache* cache)
{
    unsigned int i;

    char* data;
    mp_WorldCache = cache;
    mp_Hdr = hdr;
    mp_Section = (tBxSection*)&hdr[1]; // the section records follow the 0x50-byte header
    data = (char*)&mp_Section[hdr->m_uiNumSections];
    // ORIGINAL-PTR: the .sdb file blob: the nodes start at the next 16-byte boundary after the sections (On Tour's
    // init asserts math3d.h's (int(a) & 15) == 0 there), and the node boxes are read as t4Vectors in place.
    data = (char*)(((unsigned int)data + 0xF) & 0xFFFFFFF0);
    tBxBSPNode* nodes = (tBxBSPNode*)data;
    mp_Nodes = nodes;
    mp_Hulls = (tBxBSPHull*)&nodes[hdr->m_uiNumBSPNodes];

    for (i = 0; i < mp_Hdr->m_uiNumSections; i++) {
        mp_Section[i].m_BSP.m_pRoot = &mp_Nodes[mp_Section[i].m_BSP.m_uiRoot];
        mp_SectionState[i].state = kSection_Empty;
        mp_SectionState[i].priority = 0;
    }

    for (i = 0; i < mp_Hdr->m_uiNumBSPNodes; i++) {
        if (mp_Nodes[i].m_iInChild >= 0) {
            mp_Nodes[i].m_pInChild = &mp_Nodes[mp_Nodes[i].m_iInChild];
        } else {
            mp_Nodes[i].m_pInChild = 0;
        }
        if (mp_Nodes[i].m_iOutChild >= 0) {
            mp_Nodes[i].m_pOutChild = &mp_Nodes[mp_Nodes[i].m_iOutChild];
        } else {
            mp_Nodes[i].m_pOutChild = 0;
        }
        if (mp_Nodes[i].m_iHull >= 0) {
            mp_Nodes[i].m_pHull = &mp_Hulls[mp_Nodes[i].m_iHull];
        } else {
            mp_Nodes[i].m_pHull = 0;
        }
    }

    m_WorldBoundBox.MinPoint = *(const t4Vector*)mp_Section[0].m_BSP.m_pRoot->m_v4BoxMin.m;
    m_WorldBoundBox.MaxPoint = *(const t4Vector*)mp_Section[0].m_BSP.m_pRoot->m_v4BoxMax.m;
    return true;
}
#endif

//100%
INCLUDE_ASM("world/worldview", purge__10cWorldView);
#ifdef SKIP_ASM
/**
 * Does nothing: this cWorldView::purge has an empty body.
 */
void cWorldView::purge()
{
}
#endif

//100%
INCLUDE_ASM("world/worldview", reset__10cWorldView);
#ifdef SKIP_ASM
/**
 * Resets a world view to an empty state focused on the origin.
 *
 * Clears the cache, header, section, node and hull pointers, sets the world bound box to t4vect_Origin, empties all 64
 * section states, deactivates both stream foci and puts each at the origin with radius 0 (setFocus), and clears the
 * loaded / active section counts.
 */
void cWorldView::reset()
{
    unsigned int i;
    mp_WorldCache = 0;
    mp_Hdr = 0;
    mp_Section = 0;
    mp_Nodes = 0;
    mp_Hulls = 0;
    m_WorldBoundBox.MinPoint = t4vect_Origin;
    m_WorldBoundBox.MaxPoint = t4vect_Origin;
    for (i = 0; i < 64; i++) {
        mp_SectionState[i].state = kSection_Empty;
        mp_SectionState[i].priority = 0;
    }
    for (i = 0; i < 2; i++) {
        m_StreamFocus[i].m_bActive = 0;
        setFocus(i, t4vect_Origin, 0.0f);
    }
    m_uiNumSectionsLoaded = 0;
    m_uiNumSectionsActive = 0;
}
#endif

//100%
INCLUDE_ASM("world/worldview", update__10cWorldView);
#ifdef SKIP_ASM
extern "C" void recursiveFlushPages__10cWorldViewP10tBxBSPNode(cWorldView* self, tBxBSPNode* node);
extern "C" void cWorldView_recursiveIsEmptyPages(cWorldView* self, tBxBSPNode* node, int* ok);

/**
 * Advances each world section's load state and refreshes the two stream focuses.
 *
 * States (eSectionState): kSection_LoadQueue (activates its memory; sky sections ASKY-ESKY use block type 0, others
 * 2), kSection_Loading, kSection_UnLoadQueue, kSection_UnLoading, kSection_Loaded and kSection_Active (counted). Newly
 * loaded sections are announced to the renderer (slot 102).
 *
 */
void cWorldView::update()
{
    if (mp_Hdr == 0)
        return;
    m_uiNumSectionsLoaded = 0;
    m_uiNumSectionsActive = 0;
    for (unsigned int i = 0; i < mp_Hdr->m_uiNumSections; i++) {
        switch (mp_SectionState[i].state) {
        case kSection_Empty:
            break;
        case kSection_LoadQueue:
            if (strncmp(mp_Section[i].m_sSectionName, "ASKY", 4) == 0
                || strncmp(mp_Section[i].m_sSectionName, "BSKY", 4) == 0
                || strncmp(mp_Section[i].m_sSectionName, "CSKY", 4) == 0
                || strncmp(mp_Section[i].m_sSectionName, "DSKY", 4) == 0
                || strncmp(mp_Section[i].m_sSectionName, "ESKY", 4) == 0)
                mp_WorldCache->activateSectionMem(i, 0);
            else
                mp_WorldCache->activateSectionMem(i, 2);
            mp_WorldCache->touchPage(mp_Section[i].m_BSP.m_iGlobalHull, mp_SectionState[i].priority);
            mp_WorldCache->setPageLock(mp_Section[i].m_BSP.m_iGlobalHull, true);
            mp_SectionState[i].state = kSection_Loading;
            break;
        case kSection_Loading:
            if (mp_WorldCache->isPageLoaded(mp_Section[i].m_BSP.m_iGlobalHull)) {
                mp_SectionState[i].state = kSection_Loaded;
                cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
                ps2GraphicsMan->SectionLoaded(i);
            }
            break;
        case kSection_UnLoading:
            if (mp_WorldCache->isPageEmpty(mp_Section[i].m_BSP.m_iGlobalHull)) {
                int ok = 1;
                this->recursiveIsEmptyPages(mp_Section[i].m_BSP.m_pRoot, &ok);
                if (ok) {
                    mp_SectionState[i].state = kSection_Empty;
                    mp_WorldCache->deactivateSectionMem(i);
                    flushWorldLightCache();
                }
            }
            break;
        case kSection_Loaded:
            m_uiNumSectionsLoaded++;
            break;
        case kSection_Active:
            m_uiNumSectionsLoaded++;
            m_uiNumSectionsActive++;
            break;
        case kSection_UnLoadQueue:
            mp_WorldCache->flushPage(mp_Section[i].m_BSP.m_iGlobalHull);
            this->recursiveFlushPages(mp_Section[i].m_BSP.m_pRoot);
            mp_SectionState[i].state = kSection_UnLoading;
            break;
        }
    }
    if (PC_HOOK_HANDLED(stream_refresh, this)) { // PC: a re-simulated tick keeps the stream foci (pc/net/rollback.cpp)
        return;
    }
    for (int j = 0; j < 2; j++)
        refreshStreamFocus(j);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/worldview", recursiveFlushPages__10cWorldViewP10tBxBSPNode);
#ifdef SKIP_ASM
/**
 * Flushes every hull page under a BSP node (cWorldCache::flushPage), walking both children (+0x50, +0x54).
 *
 * The node's hull (+0x58) gives the page id (m_uiHullIndex). Called by cWorldView::update for an unloading section.
 *
 * @param node  the tBxBSPNode
 */
void cWorldView::recursiveFlushPages(tBxBSPNode* node)
{
    if (node->m_pHull != 0) {
        mp_WorldCache->flushPage(node->m_pHull->m_uiHullIndex);
    }
    if (node->m_pInChild != 0) {
        recursiveFlushPages(node->m_pInChild);
    }
    if (node->m_pOutChild != 0) {
        recursiveFlushPages(node->m_pOutChild);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/worldview", cWorldView_recursiveIsEmptyPages);
#ifdef SKIP_ASM
/**
 * Clears @p ok when any hull page under a BSP node is not empty (cWorldCache::isPageEmpty), stopping at the first.
 *
 * @param node  the tBxBSPNode
 * @param ok  set on entry; cleared when a page is still loaded
 */
void cWorldView::recursiveIsEmptyPages(tBxBSPNode* node, int* ok)
{
    if (*ok != 0) {
        tBxBSPHull* pageRef = node->m_pHull;
        if (pageRef != 0 && mp_WorldCache->isPageEmpty(pageRef->m_uiHullIndex) == 0) {
            *ok = 0;
            return;
        }
        if (node->m_pInChild != 0) {
            recursiveIsEmptyPages(node->m_pInChild, ok);
        }
        if (node->m_pOutChild != 0 && *ok != 0) {
            recursiveIsEmptyPages(node->m_pOutChild, ok);
        }
    }
}
#endif

//100%
INCLUDE_ASM("world/worldview", cWorldView_setFocus);
#ifdef SKIP_ASM
// A tBoundBox built from its two corners (EA's inline constructor).
struct tBoundBoxInit : tBoundBox {
    tBoundBoxInit(const t4Vector& a, const t4Vector& b)
    {
        MinPoint = a;
        MaxPoint = b;
    }
};

// cWorldView::setFocus
/**
 * Points one of the world view's streaming foci at a position.
 *
 * For focus @p id: stores @p pos as the load position and max(@p fRadius, 0) as the load radius, sets the focus box to
 * pos +/- fRadius, sets m_bFocusUpdate and clears its safe radii and m_iFocusTick.
 *
 * @param id  which stream focus to set (On Tour eStreamFocusID)
 * @param pos  the position to stream around
 * @param fRadius  how far around it to load
 */
void cWorldView::setFocus(int id, const t4Vector& pos, float fRadius)
{
    m_StreamFocus[id].m_v4LoadPos = pos;
    m_StreamFocus[id].m_fLoadRadius = MaxOf(fRadius, 0.0f);
    m_StreamFocus[id].m_FocusBox = tBoundBoxInit(pos, pos);
    {
        t4Vector ext;
        ext.x = fRadius;
        ext.y = fRadius;
        ext.z = fRadius;
        ext.w = 0.0f;
        m_StreamFocus[id].m_FocusBox.MinPoint -= ext;
        m_StreamFocus[id].m_FocusBox.MaxPoint += ext;
    }
    m_StreamFocus[id].m_bFocusUpdate = 1;
    m_StreamFocus[id].m_fSafeRadius = 0.0f;
    m_StreamFocus[id].m_fSafeTestRadius = 0.0f;
    m_StreamFocus[id].m_iFocusTick = 0;
}
#endif

//100%
INCLUDE_ASM("world/worldview", cWorldView_getFocus);
#ifdef SKIP_ASM
/**
 * Gets a stream focus's current position and safe radius (less a 0.5 margin).
 *
 * @param i  the focus (On Tour eStreamFocusID id)
 * @param outPos  receives the position (On Tour pos)
 * @param outT  receives the safe radius (On Tour fsafeRadius)
 * @return 1 when the focus is active and the radius positive, otherwise 0
 */
int cWorldView::getFocus(int i, t4Vector& outPos, float& outT)
{
    if (m_StreamFocus[i].m_bActive == 0) {
        return 0;
    }
    refreshStreamFocus(i);
    int valid = 1;
    outPos = m_StreamFocus[i].m_v4LoadPos;
    float safeRadius = m_StreamFocus[i].m_fSafeRadius - 0.5f;
    outT = safeRadius;
    if (!(safeRadius > 0.0f)) {
        valid = 0;
    }
    return valid;
}
#endif

//100%
INCLUDE_ASM("world/worldview", cWorldView_getTestFocus);
#ifdef SKIP_ASM
/**
 * Gets a stream focus's position and its test safe radius (less a 0.5 margin).
 *
 * @param i  the focus (On Tour eStreamFocusID id)
 * @param outPos  receives the position (On Tour pos)
 * @param outT  receives the test safe radius (On Tour fsafeRadius)
 * @return 1 when the focus is active and the radius positive, otherwise 0
 */
int cWorldView::getTestFocus(int i, t4Vector& outPos, float& outT)
{
    if (m_StreamFocus[i].m_bActive == 0) {
        return 0;
    }
    refreshStreamFocus(i);
    int valid = 1;
    outPos = m_StreamFocus[i].m_v4LoadPos;
    float safeRadius = m_StreamFocus[i].m_fSafeTestRadius - 0.5f;
    outT = safeRadius;
    if (!(safeRadius > 0.0f)) {
        valid = 0;
    }
    return valid;
}
#endif

//100%
INCLUDE_ASM("world/worldview", getNumSections__10cWorldView);
#ifdef SKIP_ASM
/**
 * Returns the number of sections in the world view.
 *
 * @return mp_Hdr->m_uiNumSections, or 0 when there is no section table
 */
int cWorldView::getNumSections()
{
    if (mp_Hdr == 0) {
        return 0;
    }
    return mp_Hdr->m_uiNumSections;
}
#endif

//100%
INCLUDE_ASM("world/worldview", getSectionName__10cWorldViewUi);
#ifdef SKIP_ASM
/**
 * Returns a world section's record, which starts with its name.
 *
 * @param i  section id
 * @return the 0x58-byte section record, or 0 when there is no header or i is out of range
 */
void* cWorldView::getSectionName(unsigned int i)
{
    tStreamDataHeader* list = mp_Hdr;
    if (list == 0 || i >= (unsigned int)list->m_uiNumSections) {
        return 0;
    }
    return (char*)&mp_Section[i];
}
#endif


//100%
INCLUDE_ASM("world/worldview", isSectionLoaded__10cWorldViewUi);
#ifdef SKIP_ASM
/**
 * Tells whether a world section is loaded (stream state 5, or 6 when it is also active).
 *
 * @param section  section id
 * @return true when loaded, false otherwise (also for an out-of-range id)
 */
bool cWorldView::isSectionLoaded(unsigned int section)
{
    if (mp_Hdr == 0 || section >= (unsigned int)mp_Hdr->m_uiNumSections) {
        return false;
    }
    return (unsigned int)(mp_SectionState[section].state - kSection_Loaded) < 2;
}
#endif

//100%
INCLUDE_ASM("world/worldview", isSectionUnLoaded__10cWorldViewUi);
#ifdef SKIP_ASM
/**
 * Tells whether a world section is fully unloaded (stream state 0).
 *
 * @param i  section id
 * @return true when unloaded, false otherwise (also for an out-of-range id)
 */
bool cWorldView::isSectionUnLoaded(unsigned int i)
{
    tStreamDataHeader* list = mp_Hdr;
    if (list == 0 || i >= (unsigned int)list->m_uiNumSections) {
        return false;
    }
    return mp_SectionState[i].state == 0;
}
#endif

//100%
INCLUDE_ASM("world/worldview", loadSection__10cWorldViewUif);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Asks the world view to stream in a world section.
 *
 * If the view has section info and @p idx is below its section count, stores @p value as the section's priority and
 * moves its state 0 (unloaded) to 1 (load requested) and 3 to 5; in state 4 the request is refused.
 *
 * @param idx  section id (On Tour id)
 * @param value  load priority (On Tour fPriority)
 * @return false when the section is in state 4 (kSection_UnLoading), else true
 */
bool cWorldView::loadSection(unsigned int idx, float value)
{
    if (mp_Hdr != 0 && idx < mp_Hdr->m_uiNumSections) {
        mp_SectionState[idx].priority = value;
        switch (mp_SectionState[idx].state) {
        case kSection_Empty:
            mp_SectionState[idx].state = kSection_LoadQueue;
            break;
        case kSection_UnLoadQueue:
            mp_SectionState[idx].state = kSection_Loaded;
            break;
        case kSection_UnLoading:
            return false;
        case kSection_LoadQueue: case kSection_Loading: case kSection_Loaded: case kSection_Active:
            break;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("world/worldview", unloadSection__10cWorldViewUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Asks for section @p idx to be unloaded.
 *
 * Loaded and Active sections go to UnLoadQueue and a LoadQueue section goes back to Empty; a section still Loading
 * refuses (returns 0). Empty, UnLoadQueue and UnLoading are left as they are. An index past m_uiNumSections, or no
 * mp_Hdr, also returns 1. Called by cSectionMan::update.
 *
 * @param idx  the section id
 * @return false while the section is loading, else true
 */
bool cWorldView::unloadSection(unsigned int idx)
{
    if (mp_Hdr != 0 && idx < mp_Hdr->m_uiNumSections) {
        switch (mp_SectionState[idx].state) {
        case kSection_Loading:
            return false;
        case kSection_Loaded: case kSection_Active:
            mp_SectionState[idx].state = kSection_UnLoadQueue;
            break;
        case kSection_LoadQueue:
            mp_SectionState[idx].state = kSection_Empty;
            break;
        case kSection_Empty: case kSection_UnLoadQueue: case kSection_UnLoading:
            break;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("world/worldview", activateSection__10cWorldViewUi);
#ifdef SKIP_ASM
/**
 * Activates a loaded world section.
 *
 * A loaded section (state 5) becomes active (6) and the world cache activates its contents (cWorldCache::activateSectionPatches).
 *
 * @param i  section id
 * @return true if the section is now active (or already was), false if it is not loaded or the id is out of range
 */
bool cWorldView::activateSection(unsigned int i)
{
    tStreamDataHeader* list = mp_Hdr;
    if (list != 0 && i < (unsigned int)list->m_uiNumSections) {
        int st = mp_SectionState[i].state;
        if (st == kSection_Loaded) {
            mp_SectionState[i].state = kSection_Active;
            mp_WorldCache->activateSectionPatches(i);
            return true;
        } else if (st == kSection_Active) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("world/worldview", deactivateSection__10cWorldViewUi);
#ifdef SKIP_ASM
/**
 * Moves section @p idx from Active back to Loaded; any other state is kept.
 *
 * No C caller in the source.
 *
 * @param idx  the section id
 * @return true for a valid index, else false
 */
bool cWorldView::deactivateSection(unsigned int idx)
{
    if (mp_Hdr != 0 && idx < (unsigned int)mp_Hdr->m_uiNumSections) {
        if (mp_SectionState[idx].state == kSection_Active) {
            mp_SectionState[idx].state = kSection_Loaded;
        }
        return true;
    }
    return false;
}
#endif
//100%
INCLUDE_ASM("world/worldview", cWorldView_getWorldBoundBox);
#ifdef SKIP_ASM
/**
 * Returns the address of the view's m_WorldBoundBox (+0x220). No C caller in the source.
 *
 * @param worldView  the cWorldView (this)
 * @return the box's address
 */
extern "C" int cWorldView_getWorldBoundBox(int worldView) {
    return worldView + 544;
}
#endif

//100%
INCLUDE_ASM("world/worldview", getHull__C10cWorldViewUi);
#ifdef SKIP_ASM
/**
 * Returns one of the world's BSP hulls.
 *
 * @param uiIdx  hull index (no range check)
 * @return the 0x44-byte hull (On Tour const tBxBSPHull*)
 */
void* cWorldView::getHull(unsigned int uiIdx) const
{
    return (char*)&mp_Hulls[uiIdx];
}
#endif

//100%
INCLUDE_ASM("world/worldview", getNumHull__C10cWorldView);
#ifdef SKIP_ASM
/**
 * Returns the number of hull pages: mp_Hdr->m_uiNumBSPHulls.
 *
 * cWorldCache::initPageMap stores it in m_uiNumHullPage.
 *
 * @return the hull count
 */
int cWorldView::getNumHull() const
{
    return (int)mp_Hdr->m_uiNumBSPHulls;
}
#endif

//100%
INCLUDE_ASM("world/worldview", isBoxValid__10cWorldViewP8t4Vector);
#ifdef SKIP_ASM
/**
 * Returns whether every hull page that @p box touches is loaded.
 *
 * First section 0's own hull page (m_BSP.m_iGlobalHull) must be loaded when it has chunks; then each Active section's
 * tree is searched with cWorldView::recursiveIsValid. No C caller in the source.
 *
 * @param box  the box (minimum and maximum corners)
 * @return 1 when all those pages are loaded
 */
int cWorldView::isBoxValid(t4Vector* box)
{
    tBxSection* cur = mp_Section;
    int ok;
    unsigned i;
    int off = cur->m_BSP.m_iGlobalHull;
    off *= 68;
    if (*(unsigned short*)(off + (int)mp_Hulls) != 0) {
        if (mp_WorldCache->isPageLoaded(cur->m_BSP.m_iGlobalHull) == 0)
            return 0;
    }
    ok = 1;
    for (i = 0; i < this->mp_Hdr->m_uiNumSections; i++) {
        if (mp_SectionState[i].state == kSection_Active)
            recursiveIsValid(mp_Section[i].m_BSP.m_pRoot, box, &ok);
    }
    return ok;
}
#endif
//100%
INCLUDE_ASM("world/worldview", recursiveIsValid__10cWorldViewP10tBxBSPNodeP8t4VectorPi);
#ifdef SKIP_ASM
struct sSecInfo_9BB8 {
    short f0;
    unsigned short id;  // 0x02
};

static inline int overlap_9BB8(const t4Vector* c, const tBxBSPNode* s)
{
    int r = 0;
    if (c[0].x <= s->m_v4BoxMax.m[0] && c[1].x >= s->m_v4BoxMin.m[0] &&
        c[0].y <= s->m_v4BoxMax.m[1] && c[1].y >= s->m_v4BoxMin.m[1] &&
        c[0].z <= s->m_v4BoxMax.m[2] && c[1].z >= s->m_v4BoxMin.m[2]) {
        r = 1;
    }
    return r;
}

/**
 * Clears @p ok when a hull page under a BSP node that overlaps @p box is not loaded (cWorldCache::isPageLoaded).
 *
 * Nodes whose box (+0x0 / +0x10) does not overlap @p box are skipped. The first child (+0x50) is visited when the
 * node's first plane (+0x20) gives a negative dot with the box's minimum, the second (+0x54) when the second plane
 * (+0x30) does with its maximum. Stops once @p ok is 0.
 *
 * @param sec  the tBxBSPNode
 * @param box  the box (minimum and maximum corners)
 * @param ok  set on entry; cleared when a page is missing
 */
void cWorldView::recursiveIsValid(tBxBSPNode* sec, t4Vector* box, int* ok)
{
    if (*ok == 0)
        return;
    if (!overlap_9BB8(box, sec))
        return;
    if (((sSecInfo_9BB8*)sec->m_pHull) != 0) {
        if (mp_WorldCache->isPageLoaded(((sSecInfo_9BB8*)sec->m_pHull)->id) == 0) {
            *ok = 0;
            return;
        }
    }
    if (sec->m_pInChild != 0) {
        if (Vec4Dot((*(t4Vector*)&sec->m_v4SplitPlaneIn), box[0]) < 0.0f) {
            recursiveIsValid(sec->m_pInChild, box, ok);
            if (*ok == 0)
                return;
        }
    }
    if (sec->m_pOutChild != 0) {
        if (Vec4Dot((*(t4Vector*)&sec->m_v4SplitPlaneOut), box[1]) < 0.0f)
            recursiveIsValid(sec->m_pOutChild, box, ok);
    }
}
#endif

//100%
INCLUDE_ASM("world/worldview", cWorldView_refreshStreamFocus);
#ifdef SKIP_ASM
extern "C" void cWorldView_recursiveTreeFocus(cWorldView* self, tBxBSPNode* section, int cam, bool loaded);

/**
 * Recomputes which hull pages stream focus @p cam needs.
 *
 * Only for an active focus (m_StreamFocus[cam].m_bActive): resets m_fSafeRadius and m_fSafeTestRadius to m_fLoadRadius,
 * runs cWorldView_recursiveTreeFocus on the root node of every Loaded or Active section (setting the safe radius only for Active ones),
 * then stores the app frame (cAppMan_TheAppMan + 0x18) in m_iFocusTick and clears m_bFocusUpdate.
 *
 * @param cam  the focus index (0 or 1)
 */
void cWorldView::refreshStreamFocus(int cam)
{
    if (m_StreamFocus[cam].m_bActive != 0) {
        int frame = cAppMan_TheAppMan->TimerTick;
        float loadRadius = m_StreamFocus[cam].m_fLoadRadius;
        m_StreamFocus[cam].m_fSafeRadius = loadRadius;
        m_StreamFocus[cam].m_fSafeTestRadius = loadRadius;
        unsigned int i;
        for (i = 0; i < (unsigned int)mp_Hdr->m_uiNumSections; i++) {
            int st = ((&mp_SectionState[0]))[i].state;
            if (st == kSection_Loaded || st == kSection_Active) {
                recursiveTreeFocus(mp_Section[i].m_BSP.m_pRoot, cam, st == kSection_Active);
            }
        }
        m_StreamFocus[cam].m_iFocusTick = frame;
        m_StreamFocus[cam].m_bFocusUpdate = 0;
    }
}
#endif

//100%
INCLUDE_ASM("world/worldview", getDistanceToBox__10cWorldViewRC8t4VectorN21);
#ifdef SKIP_ASM
// cWorldView::getDistanceToBox(const t4Vector& pos, const t4Vector& boxMin, const t4Vector& boxMax)

/**
 * Returns the distance from @p pos to an axis-aligned box, or -1 when the point is inside it.
 *
 * When the point lies outside along one axis only, that axis's gap is returned as is; otherwise the gaps of the outside
 * axes are combined as a Euclidean distance.
 *
 * @param pos  the point
 * @param boxMin  the box's minimum corner
 * @param boxMax  the box's maximum corner
 * @return the distance, or -1 inside
 */
float cWorldView::getDistanceToBox(const t4Vector& pos, const t4Vector& boxMin, const t4Vector& boxMax)
{
    bool bSpanX = boxMin.x <= pos.x && pos.x <= boxMax.x;
    bool bSpanY = boxMin.y <= pos.y && pos.y <= boxMax.y;
    bool bSpanZ = boxMin.z <= pos.z && pos.z <= boxMax.z;
    if (bSpanX && bSpanY && bSpanZ) {
        return -1.0f;
    }
    float fDist = 0.0f;
    bool bX = false;
    bool bY = false;
    bool bZ = false;
    bool bSqrt = false;
    if (bSpanX) {
        if (bSpanY) {
            bZ = true;
        } else if (bSpanZ) {
            bY = true;
        } else {
            bY = true;
            bZ = true;
            bSqrt = true;
        }
    } else {
        if (bSpanY) {
            if (bSpanZ) {
                bX = true;
            } else {
                bX = true;
                bZ = true;
                bSqrt = true;
            }
        } else {
            if (bSpanZ) {
                bX = true;
                bY = true;
                bSqrt = true;
            } else {
                bX = true;
                bY = true;
                bZ = true;
                bSqrt = true;
            }
        }
    }
    if (bX) {
        float fXdist = pos.x - boxMax.x;
        if (fXdist < 0.0f) {
            fXdist = boxMin.x - pos.x;
        }
        if (bSqrt) {
            fDist += fXdist * fXdist;
        } else {
            fDist += fXdist;
        }
    }
    if (bY) {
        float fYdist = pos.y - boxMax.y;
        if (fYdist < 0.0f) {
            fYdist = boxMin.y - pos.y;
        }
        if (bSqrt) {
            fDist += fYdist * fYdist;
        } else {
            fDist += fYdist;
        }
    }
    if (bZ) {
        float fZdist = pos.z - boxMax.z;
        if (fZdist < 0.0f) {
            fZdist = boxMin.z - pos.z;
        }
        if (bSqrt) {
            fDist += fZdist * fZdist;
        } else {
            fDist += fZdist;
        }
    }
    if (bSqrt) {
        fDist = SqrtF(fDist);
    }
    return fDist;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/worldview", cWorldView_recursiveTreeFocus);
#ifdef SKIP_ASM
extern "C" float getDistanceToBox__10cWorldViewRC8t4VectorN21(void* self, void* pos, void* bmin, void* bmax);


static inline int overlap_A028(const t4Vector* c, const tBxBSPNode* s)
{
    int r = 0;
    if (c[0].x <= s->m_v4BoxMax.m[0] && c[1].x >= s->m_v4BoxMin.m[0] &&
        c[0].y <= s->m_v4BoxMax.m[1] && c[1].y >= s->m_v4BoxMin.m[1] &&
        c[0].z <= s->m_v4BoxMax.m[2] && c[1].z >= s->m_v4BoxMin.m[2]) {
        r = 1;
    }
    return r;
}

/**
 * Touches the hull pages near stream focus @p cam under a BSP node, with a priority that falls with distance.
 *
 * For a node whose box overlaps the focus's m_FocusBox and that has a hull: inside the node's box the priority is 0.8
 * and the safe radius drops to 0 when the page is not loaded; outside it, a node farther than m_fLoadRadius is dropped
 * (with its children), the priority is (1 - distance / m_fLoadRadius) x 0.8 and the safe radius shrinks to the distance
 * of an unloaded page. The radius goes to m_fSafeRadius when @p loaded is set and to m_fSafeTestRadius when smaller;
 * the page is touched (cWorldCache::touchPage). Children are visited by the same plane tests as cWorldView::recursiveIsValid, against the focus
 * box.
 *
 * @param sec_  the tBxBSPNode
 * @param cam  the focus index
 * @param loaded  set for an Active section (updates the safe radius)
 */
void cWorldView::recursiveTreeFocus(tBxBSPNode* sec_, int cam, bool loaded)
{
    if (!overlap_A028(&m_StreamFocus[cam].m_FocusBox.MinPoint, sec_))
        return;
    if (sec_->m_pHull != 0) {
        float dist =
            getDistanceToBox__10cWorldViewRC8t4VectorN21(this, &m_StreamFocus[cam].m_v4LoadPos, sec_, sec_->m_v4BoxMax.m);
        float safeRadius = m_StreamFocus[cam].m_fSafeRadius;
        float w;
        if (dist < 0.0f) {
            w = 0.8f;
            if (mp_WorldCache->isPageLoaded(sec_->m_pHull->m_uiHullIndex) == 0)
                safeRadius = 0.0f;
        } else {
            if (m_StreamFocus[cam].m_fLoadRadius < dist)
                return;
            w = (1.0f - dist / m_StreamFocus[cam].m_fLoadRadius) * 0.8f;
            if (dist < safeRadius) {
                if (mp_WorldCache->isPageLoaded(sec_->m_pHull->m_uiHullIndex) == 0)
                    safeRadius = dist;
            }
        }
        if (loaded)
            m_StreamFocus[cam].m_fSafeRadius = safeRadius;
        if (safeRadius < m_StreamFocus[cam].m_fSafeTestRadius)
            m_StreamFocus[cam].m_fSafeTestRadius = safeRadius;
        mp_WorldCache->touchPage(sec_->m_pHull->m_uiHullIndex, w);
    }
    if (sec_->m_pInChild != 0) {
        if (Vec4Dot((*(t4Vector*)&sec_->m_v4SplitPlaneIn), m_StreamFocus[cam].m_FocusBox.MinPoint) < 0.0f)
            recursiveTreeFocus(sec_->m_pInChild, cam, loaded);
    }
    if (sec_->m_pOutChild != 0) {
        if (Vec4Dot((*(t4Vector*)&sec_->m_v4SplitPlaneOut), m_StreamFocus[cam].m_FocusBox.MaxPoint) < 0.0f)
            recursiveTreeFocus(sec_->m_pOutChild, cam, loaded);
    }
}
#endif
