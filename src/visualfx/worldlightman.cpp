#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "world/instancerecord.h"
#include "animation/rideranimbase.h"
#include "ai/rider.h"
#include "bx/math3d.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/worldlightman.h"
#include "visualfx/lensfx.h"
#include "visualfx/splashfx.h"
#include "ai/riderhandler.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "visualfx/attachedemitterfx.h"
#include "render/particle.h"
#include "camera/camera.h"
#include "world/world.h"
#include "worldpainter/worldpainterquery.h"
#include "ai/rideranim.h"
#include "visualfx/renderstateman.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "render/irradiance.h"
#include "world/worldcache.h"
#include "bx/appman.h"
#include "visualfx/snowfall.h"
#include "visualfx/transitionobj.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/avalanche.h"
#include "placementnew.h"
#include "visualfx/cutscenetransitionman.h"
#include "replay/replay.h"
#include "visualfx/transitionman.h"
#include "visualfx/fog.h"
#include "be/beintnetwork.h"
#include "intersect/overlaplist.h"

//100%
INCLUDE_ASM("visualfx/worldlightman", getRealTimeLights);
#ifdef SKIP_ASM
/**
 * Fetches the real-time lights for a lit object from the game's world light manager.
 *
 * Calls cWorldLightMan_getRealTimeLights(SSXApp->Game->WorldLightMan, @p litObject, bit 12 of the object's +0x8 as the
 * force flag). cPS2GraphicsMan_RenderModel calls it.
 *
 * @param litObject  the object being lit
 * @return the lights (cWorldLightMan_getRealTimeLights)
 */
extern "C" cIrradiance* getRealTimeLights(tInstanceRecord* litObject) {
    return SSXApp->Game->WorldLightMan->getRealTimeLights(litObject, ((int) (litObject->m_iFlags) >> 0xC) & 1);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_cWorldLightMan);
#ifdef SKIP_ASM
struct cWorldPainterManArg;
void *cWorldPainterMan_getQuery(void *, cWorldPainterManArg *)
    __asm__("cWorldPainterMan_getQuery__FPvP19cWorldPainterManArg");
extern char kWPR_Lighting_visualfx;

/**
 * Constructs the world light manager: empty light tables, the light cache and a lighting query.
 *
 * The 8 overlap nodes (OverlapNodeList) and the 32 light cache entries (LightCacheArray) are built unused (their
 * constructors). Then it keeps @p pNash in m_pNash, builds the light cache (initLightCache) and stores in m_pWPQuery
 * the world painter manager's query for kWPR_Lighting.
 *
 * @param pNash  the world's NASH data
 */
cWorldLightMan::cWorldLightMan(cBXNash* pNash)
{
    m_pNash = pNash;
    initLightCache();
    cWorld* world = SSXApp->Game->World;
    m_pWPQuery = (tWorldPainterQuery*)cWorldPainterMan_getQuery(world->m_pWorldPainterMan,
                                                                (cWorldPainterManArg *)&kWPR_Lighting_visualfx);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_14cWorldLightMan);
#ifdef SKIP_ASM
/**
 * Destroys the world light manager: its world-painter query, its light cache, then itself.
 *
 * Deletes the world-painter query (m_pWPQuery) through its virtual destructor if set, calls
 * cWorldLightMan_purgeLightCache (purgeLightCache) and frees the manager when bit 0 of g++'s delete flag is set.
 */
cWorldLightMan::~cWorldLightMan()
{
    if (m_pWPQuery != 0) {
        delete m_pWPQuery;
    }
    purgeLightCache();
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_initLightCache);
#ifdef SKIP_ASM
/**
 * Sets up the world light cache: eight empty light slots with their "RTLOverlapList" buffers and 32 free
 * light nodes.
 */
void cWorldLightMan::initLightCache()
{
    unsigned int i;
    for (i = 0; i < 8; i++) {
        OverlapNodeList[i].RID = tResourceID::Invalid();
        OverlapNodeList[i].iTick = 0;
        cOverlapList* list = (cOverlapList*)operator new(sizeof(cOverlapList), "RTLOverlapList", 0x20000000, 0);
        list->nash = m_pNash;
        list->deletecount = 0;
        list->numinstances = 0xFFFFFFFF;
        list->numpatches = 0xFFFFFFFF;
        list->numtyped = 0xFFFFFFFF;
        OverlapNodeList[i].pOverlapList = list;
    }
    for (i = 0; i < 32; i++) {
        LightCacheArray[i].iTick = 0;
        LightCacheArray[i].RID = 0xFFFFFFFF;
        LightCacheArray[i].pos = t4vect_Zero;
        LightCacheArray[i].pOverlapNode = 0;
        LightCacheArray[i].pNext = 0;
        LightCacheArray[i].pPrev = 0;
    }
    m_uiNumLightCacheEntry = 0;
    for (i = 0; i < 32; i++) {
        LightCacheHashTable[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_purgeLightCache);
#ifdef SKIP_ASM
/**
 * Frees the world light manager's light cache.
 *
 * Deletes the overlap list of each of the eight overlap nodes (allocated by initLightCache).
 */
void cWorldLightMan::purgeLightCache()
{
    unsigned int i;
    for (i = 0; i < 8; i++) {
        operator_delete((int*)OverlapNodeList[i].pOverlapList);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_getRealTimeLights);
#ifdef SKIP_ASM
extern char cIrradianceDataBase_TheDataBase[];

// A t4Vector with EA's constructors (ours has none): returned by value (hidden result pointer) and built from
// four floats. Ctor only.
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW() {}
    t4VectorXYZW(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

// tBoundBox built from its two corners (ctor only).
struct tBoundBoxCtor : tBoundBox {
    tBoundBoxCtor(const t4Vector& a, const t4Vector& b)
    {
        MinPoint = a;
        MaxPoint = b;
    }
};

extern "C" tLightCacheEntry* cWorldLightMan_evictHashTableEntry(cWorldLightMan* self, int priority);
extern "C" tOverlapListNode* cWorldLightMan_evictOverlapNode(cWorldLightMan* self, int priority);
extern "C" void cWorldLightMan_IntersectLights1(cWorldLightMan* self, void* a1, void* a2, cIrradiance* a3, int count);
extern "C" void cInstanceNode_buildMeshMat(void* obj, int a1, t4Matrix* out);
extern "C" cIrradiance* cRenderStateMan_getCustomIrradiance(void);

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline t4VectorXYZW Sub_5400(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    t4VectorXYZW r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline t4VectorXYZW Add_5400(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorXYZW r;
    __asm__ __volatile__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    t4VectorXYZW r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// The translation row of a matrix. Same-layout cast: t4VectorXYZW only adds constructors to t4Vector.
static inline t4VectorXYZW Trans_5400(const t4Matrix& m)
{
    return *(const t4VectorXYZW*)&m.row[3];
}

// The translation row of the instance's world transform (a float[4][4]; same-layout cast to the vector).
static inline t4VectorXYZW ObjPos_5400(tInstanceRecord* obj)
{
    return *(t4VectorXYZW*)&obj->m_fmTransform.m[3][0];
}

// A painted irradiance name is resolved on first use: m_nameId[0] becomes the irradiance id and m_nameId[1] the tag
// tWPNameField::kResolved (the field is the world painter's, written in place).
static inline cIrradiance* Resolve_5400(tWPNameField* ref)
{
    if (ref->m_nameId[1] != tWPNameField::kResolved) {
        ref->m_nameId[0] = ((cIrradianceDataBase*)cIrradianceDataBase_TheDataBase)->GetIDByName((const char*)ref);
        ref->m_nameId[1] = tWPNameField::kResolved;
    }
    return ((cIrradianceDataBase*)cIrradianceDataBase_TheDataBase)->Get(ref->m_nameId[0]);
}

// Pushes node onto the front of hash chain heads[slot].
static inline void Link_5400(tLightCacheEntry** heads, int slot, tLightCacheEntry* node)
{
    tLightCacheEntry** p = heads + slot;
    tLightCacheEntry* old = *p;
    node->pPrev = 0;
    node->pNext = old;
    if (old != 0) {
        old->pPrev = node;
    }
    *p = node;
}

/**
 * Returns an instance's cached real-time lighting, finding or creating its light-cache entry and relighting it when the
 * instance is new or has moved.
 *
 * The entry is looked up by the instance id (m_RID) in the 32-chain hash LightCacheHashTable (chain (id >> 8) & 0x1F);
 * a new one comes from the 32 entries of LightCacheArray (count m_uiNumLightCacheEntry) or, when they are used up,
 * from cWorldLightMan_evictHashTableEntry, the least recently used. Its tick (iTick) becomes
 * cAppMan_TheAppMan->TimerTick. The position is the translation of cInstanceNode_buildMeshMat when the instance has a
 * mesh node (m_pActiveNode), else that of its m_fmTransform; with @p force it is re-read for a known entry, which
 * relights after a move of more than 10 and reloads its irradiance after more than 500.
 *
 * On a relight the entry's overlap node (pOverlapNode, taken from cWorldLightMan_evictOverlapNode unless it still
 * belongs to this entry) gets a 2000-unit box around the position, rebuilt with cOverlapList_gettyped when new or
 * left. A reload sets the target irradiance (ObjIrradiance) to cRenderStateMan_getCustomIrradiance's custom one while
 * cRenderStateMan::m_hasCustomIrradiance is set; otherwise it queries the world painter (m_pWPQuery) at the position
 * and uses the object irradiance name (accessor 40), else the light irradiance name (37), else the default
 * cIrradianceDataBase::mDefaultId. The current set (RTlightInfo) is then the target plus the 4 strongest lights of the
 * overlap list (cWorldLightMan_IntersectLights1). getRealTimeLights calls it with bit 12 of the instance's +0x8 as
 * @p force.
 *
 * @param obj  the instance record
 * @param force  nonzero for a moving instance: re-check its position
 * @return the entry's current light set (RTlightInfo)
 */
cIrradiance* cWorldLightMan::getRealTimeLights(tInstanceRecord* obj, int force)
{
    unsigned int key = obj->m_RID;
    int slot = (key >> 8) & 0x1F;
    int found = 0;
    tLightCacheEntry* node;
    for (node = LightCacheHashTable[slot]; node != 0; node = node->pNext) {
        if (node->RID == obj->m_RID) {
            found = 1;
            break;
        }
    }
    int prio = cAppMan_TheAppMan->TimerTick;
    if (!found) {
        if (m_uiNumLightCacheEntry < 32) {
            node = &LightCacheArray[m_uiNumLightCacheEntry++];
        } else {
            node = evictHashTableEntry(prio);
        }
        node->RID = obj->m_RID;
        Link_5400(LightCacheHashTable, slot, node);
    }
    node->iTick = prio;
    int reload = 0;
    int moved = 0;
    t4VectorXYZW pos;
    if (!found) {
        reload = 1;
        moved = 1;
        if (obj->m_pActiveNode != 0) {
            t4Matrix meshMat;
            cInstanceNode_buildMeshMat(obj, 0, &meshMat);
            pos = Trans_5400(meshMat);
        } else {
            pos = ObjPos_5400(obj);
        }
    } else if (force) {
        if (obj->m_pActiveNode != 0) {
            t4Matrix meshMat;
            cInstanceNode_buildMeshMat(obj, 0, &meshMat);
            pos = Trans_5400(meshMat);
        } else {
            pos = ObjPos_5400(obj);
        }
        float moveDist = Vec4Length(Sub_5400(pos, node->pos));
        if (10.0f < moveDist) moved = 1;
        if (500.0f < moveDist) reload = 1;
    }
    if (moved) {
        node->pos = pos;
        int rebuild = 0;
        if (node->pOverlapNode == 0 || node->pOverlapNode->RID.m_uiRID != node->RID) {
            node->pOverlapNode = evictOverlapNode(node->iTick);
            node->pOverlapNode->RID.m_uiRID = node->RID;
            rebuild = 1;
        }
        node->pOverlapNode->iTick = node->iTick;
        if (!rebuild) {
            tOverlapListNode* overlapBox = node->pOverlapNode;
            int inside = 0;
            if (overlapBox->box.MinPoint.x < node->pos.x && node->pos.x < overlapBox->box.MaxPoint.x &&
                overlapBox->box.MinPoint.y < node->pos.y && node->pos.y < overlapBox->box.MaxPoint.y &&
                overlapBox->box.MinPoint.z < node->pos.z && node->pos.z < overlapBox->box.MaxPoint.z) {
                inside = 1;
            }
            if (!inside) rebuild = 1;
        }
        if (rebuild) {
            float extent = 1000.0f;
            node->pOverlapNode->box = tBoundBoxCtor(Sub_5400(node->pos, t4VectorXYZW(extent, extent, extent, 0.0f)),
                                                    Add_5400(node->pos, t4VectorXYZW(extent, extent, extent, 0.0f)));
            node->pOverlapNode->pOverlapList->gettyped(&node->pOverlapNode->box);
        }
        if (reload) {
            if (cRenderStateMan::m_hasCustomIrradiance != 0) {
                node->ObjIrradiance = *cRenderStateMan_getCustomIrradiance();
            } else {
                tWorldPainterQuery* world = m_pWPQuery;
                world->queryPosition(node->pos.x, node->pos.y, -99999.0f);
                // The getters return the painted field itself, which Resolve_5400 rewrites in place.
                tWPNameField* ref = const_cast<tWPNameField*>(&m_pWPQuery->m_data->ObjectIrradianceName());
                if (*(signed char*)ref != 0) {
                    node->ObjIrradiance = *Resolve_5400(ref);
                } else {
                    ref = const_cast<tWPNameField*>(&m_pWPQuery->m_data->LightIrradianceName());
                    if (*(signed char*)ref != 0) {
                        node->ObjIrradiance = *Resolve_5400(ref);
                    } else {
                        node->ObjIrradiance = *((cIrradianceDataBase*)cIrradianceDataBase_TheDataBase)->Get(
                                cIrradianceDataBase::mDefaultId);
                    }
                }
            }
        }
        node->RTlightInfo = node->ObjIrradiance;
        IntersectLights1(&node->pos, node->pOverlapNode->pOverlapList, &node->RTlightInfo, 4);
    }
    return &node->RTlightInfo;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_flushOverlapCache);
#ifdef SKIP_ASM
struct sWorldLight {
    char pad00[0x10];
    unsigned int id;
    char pad14[0x2C];
};

/**
 * Invalidates the world light manager's 8 overlap nodes (id -1), so the next relight rebuilds their light lists.
 *
 * The parameter is the manager itself: the 0x40-byte records start with the id at +0x10, the overlap nodes at +0x10.
 * flushWorldLightCache (world script cache) calls it on the game's WorldLightMan.
 *
 * @param lights  the world light manager (this), walked as 0x40-byte overlap nodes
 */
extern "C" void cWorldLightMan_flushOverlapCache(sWorldLight* lights)
{
    unsigned int i;
    for (i = 0; i < 8; i++) {
        lights[i].id = 0xFFFFFFFF;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_evictHashTableEntry);
#ifdef SKIP_ASM
/**
 * Takes the least recently used light-cache entry for reuse: the one of the 32 with the lowest tick, unlinked from its
 * hash chain.
 *
 * Entries with a tick (iTick) of @p priority or more are never picked. The chain (LightCacheHashTable) is
 * (RID >> 8) & 0x1F; the entry is unlinked through its pNext and pPrev links. cWorldLightMan_getRealTimeLights calls
 * it when all 32 entries are in use.
 *
 * @param priority  the current tick (cAppMan_TheAppMan->TimerTick)
 * @return the entry, or null when every tick is at least @p priority
 */
tLightCacheEntry* cWorldLightMan::evictHashTableEntry(int priority)
{
    tLightCacheEntry* best = 0;
    int min = priority + 1;
    unsigned int i;
    for (i = 0; i < 32; i++) {
        int nodePriority = LightCacheArray[i].iTick;
        if (nodePriority < min) {
            min = nodePriority;
            best = &LightCacheArray[i];
        }
    }
    // Retail loads RID together with iTick as one doubleword and hashes bits 8-12 of it.
    int64_t ridAndTick = *(int64_t*)&best->RID;
    int slot = (int)(ridAndTick >> 8) & 0x1F;
    if (best->pPrev == 0) {
        LightCacheHashTable[slot] = best->pNext;
        if (best->pNext != 0) {
            best->pNext->pPrev = 0;
        }
    } else {
        if (best->pNext == 0) {
            best->pPrev->pNext = 0;
        } else {
            best->pPrev->pNext = best->pNext;
            best->pNext->pPrev = best->pPrev;
        }
    }
    return best;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_evictOverlapNode);
#ifdef SKIP_ASM
// getRealTimeLights declares this function under its C name; define it under a second name bound to the symbol.
/**
 * Takes an overlap node for reuse: the first free one (id -1) of the 8, else the one with the oldest tick.
 *
 * Nodes with a tick of @p iCurrentTick or more are never picked. cWorldLightMan_getRealTimeLights calls it when an entry needs an overlap
 * node.
 *
 * @param iCurrentTick  the current tick (cAppMan_TheAppMan +0x18)
 * @return the node, or null when none qualifies
 */
tOverlapListNode* cWorldLightMan::evictOverlapNode(int iCurrentTick)
{
    tOverlapListNode* pNode = 0;
    int iOldest = iCurrentTick + 1;
    unsigned int i;
    for (i = 0; i < 8; i++) {
        if (OverlapNodeList[i].RID == tResourceID::Invalid()) {
            pNode = &OverlapNodeList[i];
            break;
        }
        if (OverlapNodeList[i].iTick < iOldest) {
            iOldest = OverlapNodeList[i].iTick;
            pNode = &OverlapNodeList[i];
        }
    }
    return pNode;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_IntersectLights1);
#ifdef SKIP_ASM
extern "C" void cWorldLightMan_IntersectLights(cWorldLightMan* self, void* a1, void* a2, void** out, int count);

/**
 * Adds the strongest lights of an overlap list at a point to a light set.
 *
 * cWorldLightMan_IntersectLights picks up to @p count lights (at most 32) by intensity at @p pos; each found one is
 * added to @p irradiance with cIrradiance_addWorldLight. cWorldLightMan_getRealTimeLights calls it with 4 lights and the cache
 * entry's light set.
 *
 * @param pos  the point to light
 * @param overlapList  the overlap list to search
 * @param irradiance  the light set (On Tour cIrradiance&) to add the lights to
 * @param count  the maximum number of lights
 */
void cWorldLightMan::IntersectLights1(void* pos, void* overlapList, cIrradiance* irradiance, int count)
{
    void* buf[32];
    int i;
    IntersectLights(pos, overlapList, buf, count);
    for (i = 0; i < count; i++) {
        if (buf[i] != 0) {
            irradiance->addWorldLight((float*)pos, (tLightRecord*)buf[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_IntersectLights);
#ifdef SKIP_ASM
extern "C" float cWorldLightMan_GetIntensity(cWorldLightMan* a, t4Vector* b, tLightRecord* light);


/**
 * Picks the up to @p max strongest lights of an overlap list at a point, best first.
 *
 * Walks the list's typed space nodes (numtyped, typed[]) of type 6 (lights; m_iIntersect[2]), scores each with
 * cWorldLightMan_GetIntensity and keeps the best @p max in @p outp in descending order (cleared to null first); a light must beat the
 * weakest kept score, and scores of 0 or less never count. Called by cWorldLightMan_IntersectLights1 and cRider_updateActiveLights (8
 * lights at the rider's hips).
 *
 * @param point  the point to light
 * @param mgrp  the overlap list
 * @param outp  receives the lights; @p max entries
 * @param max  how many lights to keep, at most 32
 */
void cWorldLightMan::IntersectLights(void* point, void* mgrp, void** outp, int max)
{
    cOverlapList* mgr = (cOverlapList*)mgrp;
    tLightRecord** out = (tLightRecord**)outp;
    float score[32];
    int count = 0;
    int i;
    for (i = 0; i < max; i++) {
        out[i] = 0;
        score[i] = 0.0f;
    }
    float minScore = 0.0f;
    unsigned int n = mgr->numtyped;
    for (unsigned int j = 0; j < n; j++) {
        // A typed space node of type kSNT_Light (6) is a tLightRecord, which begins with the node's next, prev, type.
        tLightRecord* lightRec = (tLightRecord*)mgr->typed[j];
        if (lightRec->m_iIntersect[2] == kSNT_Light) {
            float lightScore = GetIntensity(*(t4Vector*)point, *lightRec);
            if (minScore < lightScore) {
                int k;
                for (k = 0; k < count && lightScore < score[k]; k++) {
                }
                if (k < max) {
                    count += count < max;
                    for (int shiftIndex = count - 1; k < shiftIndex; shiftIndex--) {
                        out[shiftIndex] = out[shiftIndex - 1];
                        score[shiftIndex] = score[shiftIndex - 1];
                    }
                    out[k] = lightRec;
                    score[k] = lightScore;
                }
                minScore = score[max - 1];
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_GetIntensity);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.


static inline float Atten_5D30(tLightRecord* l, float dist)
{
    if (l->m_fMaxDistance < 5000.0f || dist <= 3750.0f) {
        return 1.0f;
    }
    return 1.0f - (dist - 3750.0f) * 0.0008f;
}

static inline float Fall_5D30(tLightRecord* l, float inv)
{
    int p = l->m_cDecayRate;
    float s = inv * 100.0f;
    if (s < 1.0f) {
        switch (p) {
        case 1:
            return s;
        case 2:
            return s * s;
        case 3:
            return s * s * s;
        }
    }
    return 1.0f;
}

static inline float PowN_5D30(float x, int n)
{
    if (x == 0.0f) {
        return 0.0f;
    }
    if (n < 0) {
        x = 1.0f / x;
        n = -n;
    }
    float r = 1.0f;
    while (n) {
        if (n & 1) {
            r *= x;
        }
        n >>= 1;
        x *= x;
    }
    return r;
}

static inline float Pow_5D30(float x, int n)
{
    switch (n) {
    case 0:
        return 1.0f;
    case 1:
        return x;
    case 2:
        return x * x;
    case 3:
        return x * x * x;
    case 4:
        return x * x * x * x;
    default:
        return PowN_5D30(x, n);
    }
}

/**
 * Returns a light's intensity at a point, by light type (eNEWLightType): directional, spot, point or ambient.
 *
 * A directional light (+0x10) returns the scale (+0x18). Spot and point lights need the point within the radius (+0x1C,
 * cWorldLightMan_CalcLightDist); the result is scale * intensity (+0x14) * the falloff (with s = 100 / distance below
 * 1: s, s^2 or s^3 for falloff 1, 2 or 3 at +0x64, else 1) * the distance fade (1, or 1 - (distance - 3750) * 0.0008
 * for a radius of 5000 or more past 3750). A spot also needs the cosine to the light direction at least the outer value
 * (+0x60) and multiplies by cosine^n (n = +0x65) inside the inner value (+0x5C), else by inner^n scaled linearly
 * between outer and inner. An ambient light or any other type gives 0. Likely bug: for a radius above 5000 the fade
 * turns negative past a distance of 5000.
 *
 * @param point  the point to light
 * @param lp  the light record
 * @return the intensity
 */
float cWorldLightMan::GetIntensity(const t4Vector& point, const tLightRecord& lp)
{
    tLightRecord* light = (tLightRecord*)&lp;
    float dist;
    float inv;
    float dot;
    float att;
    float amount;
    switch (light->m_eLightType) {
    case eNEWLight_Directional:
        return light->m_fRGBIntensity;
    case eNEWLight_Spot:
        if (CalcLightDist(&point, light, &dist, &inv, &dot)) {
            if (dot >= light->mSpotOuterCos) {
                att = Atten_5D30(light, dist);
                amount = Fall_5D30(light, inv) * light->m_fIntensity * att;
                if (light->mSpotInnerCos <= dot) {
                    amount *= Pow_5D30(dot, light->m_cDropOff);
                } else {
                    amount *= Pow_5D30(light->mSpotInnerCos, light->m_cDropOff);
                    amount *= (dot - light->mSpotOuterCos) / (light->mSpotInnerCos - light->mSpotOuterCos);
                }
                return light->m_fRGBIntensity * amount;
            }
        }
        break;
    case eNEWLight_Point:
        if (CalcLightDist(&point, light, &dist, &inv, 0)) {
            att = Atten_5D30(light, dist);
            amount = Fall_5D30(light, inv) * light->m_fIntensity * att;
            return light->m_fRGBIntensity * amount;
        }
        break;
    case eNEWLight_Ambient:
        return 0.0f;
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_CalcLightDist);
#ifdef SKIP_ASM
/**
 * Measures a point against a light: fails outside the light's radius, else returns the distance, its inverse and the
 * cosine to the light's direction.
 *
 * Uses the light's position (+0x38), radius (+0x1C) and direction (+0x2C); the cosine is -(offset . direction) /
 * distance, written only when @p outDot is not null. A zero distance gives distance and inverse 1.
 *
 * @param point  the point
 * @param light  the light record
 * @param outDist  receives the distance
 * @param outInvDist  receives 1 / distance
 * @param outDot  receives the cosine, or null
 * @return true when the point is within the radius, else false
 */
bool cWorldLightMan::CalcLightDist(const t4Vector* point, const tLightRecord* light, float* outDist, float* outInvDist,
                                   float* outDot)
{
    float dx = light->m_fvWorldPos[0] - point->x;
    float dy = light->m_fvWorldPos[1] - point->y;
    float dz = light->m_fvWorldPos[2] - point->z;
    float distSq = dx * dx + dy * dy + dz * dz;
    float dist;
    float inv;
    if (light->m_fMaxDistance * light->m_fMaxDistance < distSq) {
        return false;
    }
    if (distSq != 0.0f) {
        dist = SqrtF(distSq);
        inv = 1.0f / dist;
    } else {
        inv = 1.0f;
        dist = 1.0f;
    }
    if (outDot != 0) {
        *outDot = -(dx * light->m_fvDirection[0] + dy * light->m_fvDirection[1] + dz * light->m_fvDirection[2]) * inv;
    }
    *outDist = dist;
    *outInvDist = inv;
    return true;
}
#endif
