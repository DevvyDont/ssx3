#include "common.h"
#include "render/particle.h"
#include "be/beinterface.h"
#include "visualfx/attachedemitterfx.h"
#include "ai/rider.h"
#include "worldpainter/worldpainterquery.h"
#include "world/instancerecord.h"
#include "vtable.h"
#include "render/irradiance.h"
#include "world/worldcache.h"
#include "visualfx/worldlightman.h"
#include "bx/appman.h"
#include "ui/uithing.h"
#include "visualfx/snowfall.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/transitionobj.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/lensfx.h"
#include "visualfx/cutscenetransitionman.h"
#include "visualfx/avalanche.h"
#include "replay/replay.h"
#include "visualfx/transitionman.h"
#include "bx/math3d.h"
#include "visualfx/fog.h"
#include "ai/riderhandler.h"
#include "replay/bxreplayframe.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "intersect/overlaplist.h"

//100%
INCLUDE_ASM("visualfx/worldlightman", cWorldLightMan_initLightCache);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern char str_RTLOverlapList[];


extern t4Vector t4vect_Zero;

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
        cOverlapList* list = (cOverlapList*)operator new(sizeof(cOverlapList), str_RTLOverlapList, 0x20000000, 0);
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
void operator_delete(int*);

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
extern int cIrradianceDataBase_mDefaultId;
extern int cRenderStateMan_m_hasCustomIrradiance;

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
extern "C" void cOverlapList_gettyped(cOverlapList* list, tBoundBox* box);
extern "C" cIrradiance* cRenderStateMan_getCustomIrradiance(void);
extern "C" int cIrradianceDataBase_GetIDByName(void*, void*);
extern "C" cIrradiance* cIrradianceDataBase_Get(void* self, int i);

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline t4VectorXYZW Sub_5400(const t4Vector& a, const t4Vector& b)
{
    t4VectorXYZW r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline t4VectorXYZW Add_5400(const t4Vector& a, const t4Vector& b)
{
    t4VectorXYZW r;
    __asm__ __volatile__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
}

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float Length_5400(const t4Vector& v)
{
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %1, $vi22\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(v));
    return r;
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
        ref->m_nameId[0] = cIrradianceDataBase_GetIDByName(cIrradianceDataBase_TheDataBase, ref);
        ref->m_nameId[1] = tWPNameField::kResolved;
    }
    return cIrradianceDataBase_Get(cIrradianceDataBase_TheDataBase, ref->m_nameId[0]);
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

// Irradiance-name getter @p slot (37 LightIrradianceName, 40 ObjectIrradianceName) of the painted lighting data.
static inline tWPNameField* GetRef_5400(tWPInGameData* o, int slot)
{
    sVEntry<tWPNameField*(void*)>* vt = (sVEntry<tWPNameField*(void*)>*)VPTR_OF(tWPInGameData, o);
    return vt[slot].fn(vthis(o, vt[slot]));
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
 * cRenderStateMan_m_hasCustomIrradiance is set; otherwise it queries the world painter (m_pWPQuery) at the position
 * and uses the object irradiance name (accessor 40), else the light irradiance name (37), else the default
 * cIrradianceDataBase_mDefaultId. The current set (RTlightInfo) is then the target plus the 4 strongest lights of the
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
        float moveDist = Length_5400(Sub_5400(pos, node->pos));
        if (10.0f < moveDist) moved = 1;
        if (500.0f < moveDist) reload = 1;
    }
    if (moved) {
        node->pos = pos;
        int rebuild = 0;
        if (node->pOverlapNode == 0 || node->pOverlapNode->RID.m_uiRID != node->RID) {
            node->pOverlapNode = cWorldLightMan_evictOverlapNode(this, node->iTick);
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
            cOverlapList_gettyped(node->pOverlapNode->pOverlapList, &node->pOverlapNode->box);
        }
        if (reload) {
            if (cRenderStateMan_m_hasCustomIrradiance != 0) {
                node->ObjIrradiance = *cRenderStateMan_getCustomIrradiance();
            } else {
                tWorldPainterQuery* world = m_pWPQuery;
                world->queryPosition(node->pos.x, node->pos.y, -99999.0f);
                tWPNameField* ref = GetRef_5400(m_pWPQuery->m_data, 40);
                if (*(signed char*)ref != 0) {
                    node->ObjIrradiance = *Resolve_5400(ref);
                } else {
                    ref = GetRef_5400(m_pWPQuery->m_data, 37);
                    if (*(signed char*)ref != 0) {
                        node->ObjIrradiance = *Resolve_5400(ref);
                    } else {
                        node->ObjIrradiance = *cIrradianceDataBase_Get(cIrradianceDataBase_TheDataBase, cIrradianceDataBase_mDefaultId);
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
    // PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t off-PS2.
    long ridAndTick = *(long*)&best->RID;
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
extern "C" void cIrradiance_addWorldLight(void* a, void* b, void* c);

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
            cIrradiance_addWorldLight(irradiance, pos, buf[i]);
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
            float lightScore = GetIntensity((t4Vector*)point, lightRec);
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
extern "C" float cWorldLightMan_GetIntensity(cWorldLightMan* a, t4Vector* b, tLightRecord* light);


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
float cWorldLightMan::GetIntensity(t4Vector* point, tLightRecord* lp)
{
    tLightRecord* light = (tLightRecord*)lp;
    float dist;
    float inv;
    float dot;
    float att;
    float amount;
    switch (light->m_eLightType) {
    case eNEWLight_Directional:
        return light->m_fRGBIntensity;
    case eNEWLight_Spot:
        if (CalcLightDist(point, light, &dist, &inv, &dot)) {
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
        if (CalcLightDist(point, light, &dist, &inv, 0)) {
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
bool cWorldLightMan::CalcLightDist(const t4Vector* point, tLightRecord* light, float* outDist, float* outInvDist,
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
        // PORT: sqrt.s (sqrtf without errno check)
        __asm__("sqrt.s %0, %1" : "=f"(dist) : "f"(distSq));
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

//100%
INCLUDE_ASM("visualfx/worldlightman", __8cCheatFXi);
#ifdef SKIP_ASM
/**
 * Constructs a rider's cheat-code tracker (cRider is its virtual base); the cheat state starts cleared.
 *
 * In a complete object the cRider virtual base (at +0x10) is built first.
 */
cCheatFX::cCheatFX()
{
    resetStates();
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_8cCheatFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Destroys a rider's cheat-code tracker: restores its vtables, then destroys the virtual cRider base when in
 * charge.
 */
cCheatFX::~cCheatFX()
{
}

#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCheatFX_reset__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty reset).
 */
void cCheatFX::reset()
{
}
#endif

extern "C" void* memset(void*, int, int);

//100%
INCLUDE_ASM("visualfx/worldlightman", cCheatFX_resetStates__FPv);
#ifdef SKIP_ASM
/**
 * Clears the cheat state (state, step, count and input bits).
 *
 * @return the cleared state's address (the memset result; On Tour's version returns nothing)
 */
void* cCheatFX::resetStates()
{
    return memset((&m_cheatState.m_state), 0, 4);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCheatFX_update);
#ifdef SKIP_ASM
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
// PORT: called for effect only; bound by asm label so the call has no value
void cCheatFX_resetStates_v(void* self) __asm__("cCheatFX_resetStates__FPv");
struct sWLCode6910;
extern "C" void cCheatFX_updateState(cCheatFX* self);
extern int cCheatFX_m_resetStates;

extern t4Vector t4vect_Origin;

struct sVE6518 {
    short delta;
    short index;
    int (*fn)(void*);
};



// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float len6518(const t4Vector& v)
{
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %1, $vi22\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(v));
    return r;
}

// PORT: PS2-only VU0 inline asm (normalize via rsqrt).
static inline t4Vector norm6518(const t4Vector& v)
{
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(v)
        : "memory");
    return r;
}

// PORT: PS2-only VU0 inline asm (vector * scalar).
static inline t4Vector scale6518(const t4Vector& v, float s)
{
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
}

// PORT: PS2-only VU0 inline asm (in-place v *= s).
static inline void scaleEq6518(t4Vector& v, float s)
{
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "lqc2      $vf4, %0\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline t4Vector add6518(const t4Vector& a, const t4Vector& b)
{
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
}


/**
 * Runs the rider's cheat for a tick: reads the entered inputs and, while the cheat is on, applies its rider
 * overrides.
 *
 * The cheat is forced off in network games (state reset to kCheat_Entering). While kCheat_On, the rider is held at
 * uber level eUS_UltraUber with full boost and its speed is pulled toward a set maximum and steered toward its facing
 * direction. The closing test (x < 0 and x >= 0) can never be true, so the velocity reset after it is dead code.
 */
void cCheatFX::update()
{
    if (isComputer() != 0) {
        return;
    }
    if (cCheatFX_m_resetStates >= 2) {
        cCheatFX_resetStates_v(this);
        cCheatFX_m_resetStates--;
    }
    updateState();
    cBE_getInterface_Fv(SSXApp->BE, 7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
        m_cheatState.m_state = 0;
    }
    if (m_cheatState.m_state == tCheatState::kCheat_On) {
        mUberLevel = eUS_UltraUber;
        mAllowNaturalAir = (m_cheatState.m_misc >> 1) & 1;
        BoostPowerBar = 1.0f;
        mUberTimer = 60.0f;
        mPowerUpTrickTimer = 60.0f;
        mPowerUpBoostTimer = 60.0f;
        mBoostMode = 0;
    } else {
        mAllowNaturalAir = 1;
        if (mUberLevel != eUS_UltraUber) {
            return;
        }
        mUberLevel = 0;
        BoostPowerBar = 0.0f;
        mUberTimer = 0.0f;
        mPowerUpTrickTimer = 0.0f;
        mPowerUpBoostTimer = 0.0f;
        mBoostMode = 1;
    }
    cRider* curRider = this;
    if (curRider->mUberLevel != eUS_UltraUber) {
        return;
    }
    if (!(0.0f < curRider->mBoostStrength)) {
        return;
    }
    float len = len6518(curRider->mVelocity);
    if (len < curRider->mBoostMaxSpeed && len != 0.0f) {
        curRider->mVelocity = norm6518(curRider->mVelocity);
        scaleEq6518(mVelocity,
                mBoostMaxSpeed * mCheatSpeedLerp + len * (1.0f - mCheatSpeedLerp));
        len = len6518(mVelocity);
    }
    curRider = this;
    if (curRider->mCheatSteerAlign == 0.0f) {
        return;
    }
    if (!(0.0010000000474974513f < len6518(curRider->mGroundForward))) {
        return;
    }
    if (!(9.999999747378752e-05f < len6518(curRider->mVelocity))) {
        return;
    }
    curRider->mVelocity = add6518(scale6518(norm6518(curRider->mGroundForward),
            len * mCheatSteerAlign),
                     scale6518(norm6518(mVelocity), len * (1.0f - mCheatSteerAlign)));
    curRider = this;
    if (curRider->mVelocity.x < 0.0f && curRider->mVelocity.x >= 0.0f) {
        curRider->mVelocity = t4vect_Origin;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCheatFX_render__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty render).
 */
void cCheatFX::render()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCheatFX_updateState);
#ifdef SKIP_ASM

extern signed char cCheatFX_m_cheatStateEnterCounts[];
extern int cCheatFX_m_resetStates;
extern "C" void cCheatFX_clearInput(cCheatFX* self);
extern "C" int cCheatFX_getInput(cCheatFX* self);

/**
 * Advances a cheat effect's code state machine (m_cheatState) by this frame's cheat input, then clears the input.
 *
 * The input is cCheatFX_getInput's bits kCheatBit_Boost, kCheatBit_Jump and kCheatBit_Handplant (0x10, 0x20, 0x40) of
 * m_misc (set by cCheatFX_setCheatInput), cleared by cCheatFX_clearInput. With no input it clears the held bit 0 of
 * m_misc; while bit 0 is set further input is ignored, so each press counts once. kCheat_Failed (-1): a handplant
 * starts the code again (state, index, count and misc 0). kCheat_Entering (0): a boost counts up m_count; a jump
 * compares m_count with cCheatFX_m_cheatStateEnterCounts[m_index] and either advances m_index (after kCheatCodeSteps
 * steps, kCheat_On) or drops to kCheat_Failed. kCheat_On (1): a jump and a handplant together set
 * cCheatFX_m_resetStates to 8; otherwise a handplant toggles bit 1 of m_misc. cCheatFX_update calls it.
 */
void cCheatFX::updateState()
{
    int cheatInput = getInput();
    clearInput();
    if (cheatInput == 0) {
        m_cheatState.m_misc &= ~1;
        return;
    }
    if (m_cheatState.m_misc & 1) {
        return;
    }
    m_cheatState.m_misc |= 1;
    switch (m_cheatState.m_state) {
    case tCheatState::kCheat_Failed:
        if (cheatInput & kCheatBit_Handplant) {
            m_cheatState.m_state = tCheatState::kCheat_Entering;
            m_cheatState.m_count = 0;
            m_cheatState.m_index = 0;
            m_cheatState.m_misc = 0;
        }
        break;
    case tCheatState::kCheat_Entering:
        if (cheatInput & kCheatBit_Boost) {
            m_cheatState.m_count++;
        } else if (cheatInput & kCheatBit_Jump) {
            if (m_cheatState.m_count == cCheatFX_m_cheatStateEnterCounts[(signed char)m_cheatState.m_index]) {
                m_cheatState.m_count = 0;
                m_cheatState.m_index++;
                if (m_cheatState.m_index == tCheatState::kCheatCodeSteps) {
                    m_cheatState.m_index = 0;
                    m_cheatState.m_count = 0;
                    m_cheatState.m_state = tCheatState::kCheat_On;
                }
            } else {
                m_cheatState.m_state = tCheatState::kCheat_Failed;
            }
        }
        break;
    case tCheatState::kCheat_On:
        if (cheatInput == (kCheatBit_Jump | kCheatBit_Handplant)) {
            cCheatFX_m_resetStates = 8;
        } else if (cheatInput & kCheatBit_Handplant) {
            m_cheatState.m_misc ^= 2;
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCheatFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the cheat state (4 bytes) to a replay frame.
 *
 * @param stream  the replay frame (On Tour cReplayFramePtr* data)
 */
void cCheatFX::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((char*)&m_cheatState, 4);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCheatFX_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the cheat state (4 bytes) back from a replay frame.
 *
 * @param stream  the replay frame (On Tour cReplayFramePtr* data)
 */
void cCheatFX::readFromReplayFrame(cBxReplayFrame* stream)
{
    stream->read((char*)&m_cheatState, 4);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCheatFX_setCheatInput);
#ifdef SKIP_ASM
/**
 * Records one of the three cheat-sequence inputs (bits kCheatBit_Boost, kCheatBit_Jump, kCheatBit_Handplant of
 * m_misc) for the next update.
 *
 * The rider code sends them: kCheatInput_Boost on a boost press, kCheatInput_Jump on a jump press,
 * kCheatInput_Handplant from the handplant check. kCheatCodeSteps (9) counted steps that match
 * cCheatFX_m_cheatStateEnterCounts turn the cheat on.
 *
 * @param type  the input, an eCheatInput (On Tour flag)
 */
void cCheatFX::setCheatInput(int type)
{
    switch (type) {
    case kCheatInput_Boost:
        m_cheatState.m_misc |= kCheatBit_Boost;
        break;
    case kCheatInput_Jump:
        m_cheatState.m_misc |= kCheatBit_Jump;
        break;
    case kCheatInput_Handplant:
        m_cheatState.m_misc |= kCheatBit_Handplant;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCheatFX_clearInput);
#ifdef SKIP_ASM
/**
 * Clears a cheat effect's pending cheat input (bits 0x10, 0x20, 0x40 of m_cheatState.m_misc).
 *
 * cCheatFX_updateState calls it after reading the input.
 */
void cCheatFX::clearInput()
{
    unsigned char* flagByte = &m_cheatState.m_misc;
    *flagByte &= 0x8f;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCheatFX_getInput);
#ifdef SKIP_ASM
/**
 * Returns a cheat effect's pending cheat input: bits 0x10, 0x20 and 0x40 of m_cheatState.m_misc.
 *
 * cCheatFX_updateState reads it.
 *
 * @return the input bits
 */
int cCheatFX::getInput()
{
    return m_cheatState.m_misc & 0x70;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", func_002F6B48);
#ifdef SKIP_ASM
/**
 * Returns @p self unchanged.
 *
 * The definition is variadic, so it first spills the argument registers. Nothing in the retail code references it.
 *
 * @return @p self
 */
extern "C" void* func_002F6B48(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", func_002F6B88);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern float cfm_sav_Render_Halo_SUN_kSunColour_21[4];
extern float cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_21[4];
extern float cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_21[4];
extern float cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_21[4];
extern float cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_21[4];
extern float cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_21[4];
extern float D_004D5810[4];
extern float D_004D5820[4];
extern float D_004D5830[4];
extern float D_004D5840[4];
extern float D_004D5850[4];
extern float D_004D5860[4];
extern float D_004D5870[4];
extern float D_004D5880[4];
extern float D_004D5890[4];
extern float D_004D58A0[4];
extern float D_004D58B0[4];
extern float D_004D58C0[4];
extern float D_004D58D0[4];
extern float D_004D58E0[4];
extern float D_004D58F0[4];
extern float D_004D5900[4];
extern float D_004D5910[4];
extern float D_004D5920[4];
extern float D_004D5930[4];
extern float D_004D5940[4];
extern float D_004D5950[4];
extern float D_004D5960[4];
extern float D_004D5970[4];
extern float D_004D5980[4];
extern float D_004D5990[4];
extern float D_004D59A0[4];
extern float D_004D59B0[4];
extern float D_004D59C0[4];
extern float D_004D59D0[4];
extern float D_004D59E0[4];
extern float D_004D59F0[4];
extern float D_004D5A00[4];
extern float D_004D5A10[4];
extern float D_004D5A20[4];
extern float D_004D5A30[4];
extern float D_004D5A40[4];
extern float D_004D5A50[4];
extern float D_004D5A60[4];
extern float D_004D5A70[4];
extern float D_004D5A80[4];
extern float D_004D5A90[4];
extern float D_004D5AA0[4];
extern float D_004D5AB0[4];
extern float D_004D5AC0[4];
extern float D_004D5AD0[4];
extern float D_004D5AE0[4];
extern float D_004D5AF0[4];
extern float D_004D5B00[4];
extern float D_004D5B10[4];
extern float D_004D5B20[4];
extern float cAngerFX_aggression4Colour[4];
extern float cAngerFX_aggression3Colour[4];
extern float cAngerFX_aggression2Colour[4];
extern float cAngerFX_aggressionLowColour[4];
extern float D_004FAAF0[4];
extern float ColourScale[4];
extern float D_004FAB10[4];
extern float D_004FAB20[4];
extern float D_004FAB30[4];
extern float D_004FAB40[4];
extern float D_004FAB50[4];
extern float D_004FAB60[4];
extern float D_004FAB70[4];
extern float kLens0Colour[4];
extern float D_004FAB90[4];
extern float kLens1Colour[4];
extern float D_004FABB0[4];
extern float kLens2Colour[4];
extern float D_004FABD0[4];
extern float kLens3Colour[4];
extern float D_004FABF0[4];
extern float kLens4Colour[4];
extern float D_004FAC10[4];
extern float kLens5Colour[4];
extern float D_004FAC30[4];
extern float D_004FAC40[4];
extern float D_004FAC50[4];
extern float D_004FAC60[4];
extern float D_004FAC70[4];
extern float D_004FAC80[4];
extern int D_004A5530;
extern int D_004A5538;
extern int D_004A553C;
extern int kWPR_MusicTrigger[2];
extern int kWPR_Mix[2];
extern int kWPR_Ambience[2];
extern int kWPR_Speech[2];
extern int kWPR_Camera[2];
extern int kWPR_Fog[2];
extern int kWPR_LightGlow[2];
extern int kWPR_ScreenTint[2];
extern int kWPR_SkyBox[2];
extern int kWPR_Sun[2];
extern int kWPR_Surface[2];
extern int kWPR_Lighting[2];
extern int kWPR_Weather[2];
extern int kWPR_Danger[2];
extern float kBeamPulseRate;
extern int cRenderStateMan_m_customIrradiance;
extern int D_004A55B4;
extern float kSplashScreenCenter;
extern float D_004A55BC;
struct sWlV3 {
    float x, y, z;
    sWlV3() {}
    sWlV3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
};
static inline void setCol(float* c, float a, const sWlV3& v)
{
    c[0] = a;
    c[1] = v.x;
    c[2] = v.y;
    c[3] = v.z;
}
struct sWlAvElem {
    char pad[0x30];
    sWlAvElem() {}
};
extern "C" void* cDynamicColourEmitter_cDynamicColourEmitter(void* self);
extern "C" void _$_20tActiveAvalancheNode(void* self, int flags);
struct sWlFx {
    char pad[0xD0];
    char emitter[0x2F0 - 0xD0];
    sWlFx() { cDynamicColourEmitter_cDynamicColourEmitter(emitter); }
};
struct sWlRsm {
    char pad[0xF0];
    sWlRsm() {}
};
inline void* operator new[](unsigned int, void* p) { return p; }
extern sWlAvElem vertlist[];
extern sWlAvElem collisionvertlist[];
extern sWlFx cAvalanche_m_activeNodes[];
// one past the end of cAvalanche_m_activeNodes[64] (the linker names that address cRenderStateMan_m_state)
extern sWlFx cRenderStateMan_m_state_end[] __asm__("cRenderStateMan_m_state");
extern sWlRsm cRenderStateMan_m_state[];
static inline void initE(int* p, int n)
{
    *(char*)p = n;
    *p = (*p & 0xFF) | (n << 8);
}
// Static constructors/destructors of this lump: the colour table, the avalanche particle
// arrays and fx objects (vertlist, collisionvertlist, cAvalanche_m_activeNodes), the render-state
// entries (cRenderStateMan_m_state) and the light colour presets.
void sti_002F6B88(int init, int prio) __asm__("func_002F6B88");
/**
 * Runs the static constructors (@p init nonzero) or destructors (@p init 0) of this visual-effects unit's globals.
 *
 * Acts only for @p prio DEFAULT_INIT_PRIORITY (0xFFFF). Construction fills the colour preset table
 * cfm_sav_Render_Halo_SUN_kSunColour_21..cAngerFX_aggressionLowColour (a, r, g, b), sets the region type constants kWPR_MusicTrigger..kWPR_Danger to 0..13,
 * constructs vertlist (2048), collisionvertlist (64) and cAvalanche_m_activeNodes (64, each with a
 * cDynamicColourEmitter at +0xD0), sets kBeamPulseRate to 2 pi, constructs the 8 cRenderStateMan_m_state rows, clears
 * the custom irradiance name cRenderStateMan_m_customIrradiance, copies presets into the colours D_004FAAF0..D_004FAC80
 * and sets kSplashScreenCenter, D_004A55BC to 320, 240. Destruction runs tActiveAvalancheNode::~tActiveAvalancheNode on the 64
 * active avalanche nodes, last first. func_002F8370 and func_002F8390 call it.
 *
 * @param init  nonzero to construct, 0 to destroy
 * @param prio  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
void sti_002F6B88(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init) {
            cfm_sav_Render_Halo_SUN_kSunColour_21[0] = 1.0f;
            cfm_sav_Render_Halo_SUN_kSunColour_21[1] = 1.0f;
            cfm_sav_Render_Halo_SUN_kSunColour_21[2] = 1.0f;
            cfm_sav_Render_Halo_SUN_kSunColour_21[3] = 0.5f;
            cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_21[0] = 0.4998680055141449f;
            cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_21[1] = 1.0f;
            cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_21[2] = 1.0f;
            cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_21[3] = 0.0f;
            cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_21[0] = 0.12951700389385223f;
            cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_21[1] = 1.0f;
            cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_21[2] = 1.0f;
            cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_21[3] = 0.0f;
            cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_21[0] = 0.22426900267601013f;
            cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_21[1] = 0.9402310252189636f;
            cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_21[2] = 0.5425059795379639f;
            cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_21[3] = 0.0004030000127386302f;
            cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_21[0] = 0.4652079939842224f;
            cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_21[1] = 0.32170501351356506f;
            cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_21[2] = 0.9943439960479736f;
            cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_21[3] = 0.0f;
            cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_21[0] = 0.17792600393295288f;
            cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_21[1] = 1.0f;
            cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_21[2] = 1.0f;
            cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_21[3] = 0.0f;
            D_004D5810[0] = 0.4411740005016327f;
            D_004D5810[1] = 0.41388601064682007f;
            D_004D5810[2] = 0.3211260139942169f;
            D_004D5810[3] = 0.4398239850997925f;
            D_004D5820[0] = 0.500997006893158f;
            D_004D5820[1] = 0.24849599599838257f;
            D_004D5820[2] = 1.0f;
            D_004D5820[3] = 1.0f;
            D_004D5830[0] = 0.27687299251556396f;
            D_004D5830[1] = 0.6395620107650757f;
            D_004D5830[2] = 0.13423900306224823f;
            D_004D5830[3] = 0.0f;
            D_004D5840[0] = 0.8936439752578735f;
            D_004D5840[1] = 0.5263469815254211f;
            D_004D5840[2] = 0.5051450133323669f;
            D_004D5840[3] = 0.8687300086021423f;
            D_004D5850[0] = 1.0f;
            D_004D5850[1] = 1.0f;
            D_004D5850[2] = 1.0f;
            D_004D5850[3] = 1.0f;
            D_004D5860[0] = 1.0f;
            D_004D5860[1] = 0.0f;
            D_004D5860[2] = 0.0f;
            D_004D5860[3] = 0.0f;
            D_004D5870[0] = 1.0f;
            D_004D5870[1] = 0.550000011920929f;
            D_004D5870[2] = 0.5350000262260437f;
            D_004D5870[3] = 0.550000011920929f;
            D_004D5880[0] = 1.0f;
            D_004D5880[1] = 1.0f;
            D_004D5880[2] = 1.0f;
            D_004D5880[3] = 1.0f;
            D_004D5890[0] = 1.0f;
            D_004D5890[1] = 1.0f;
            D_004D5890[2] = 1.0f;
            D_004D5890[3] = 1.0f;
            D_004D58A0[0] = 1.0f;
            D_004D58A0[1] = 0.0f;
            D_004D58A0[2] = 0.0f;
            D_004D58A0[3] = 0.0f;
            D_004D58B0[0] = 1.0f;
            D_004D58B0[1] = 0.0f;
            D_004D58B0[2] = 0.0f;
            D_004D58B0[3] = 0.0f;
            D_004D58C0[0] = 1.0f;
            D_004D58C0[1] = 1.0f;
            D_004D58C0[2] = 1.0f;
            D_004D58C0[3] = 1.0f;
            D_004D58D0[0] = 1.0f;
            D_004D58D0[1] = 0.5f;
            D_004D58D0[2] = 1.0f;
            D_004D58D0[3] = 0.5f;
            D_004D58E0[0] = 1.0f;
            D_004D58E0[1] = 0.5f;
            D_004D58E0[2] = 1.0f;
            D_004D58E0[3] = 0.5f;
            D_004D58F0[0] = 1.0f;
            D_004D58F0[1] = 0.5f;
            D_004D58F0[2] = 1.0f;
            D_004D58F0[3] = 0.5f;
            D_004D5900[0] = 1.0f;
            D_004D5900[1] = 0.7828119993209839f;
            D_004D5900[2] = 0.06171900033950806f;
            D_004D5900[3] = 0.03984399884939194f;
            D_004D5910[0] = 1.0f;
            D_004D5910[1] = 1.0f;
            D_004D5910[2] = 0.7988259792327881f;
            D_004D5910[3] = 0.0f;
            D_004D5920[0] = 0.9886710047721863f;
            D_004D5920[1] = 0.9230499863624573f;
            D_004D5920[2] = 0.34311699867248535f;
            D_004D5920[3] = 0.0f;
            D_004D5930[0] = 1.0f;
            D_004D5930[1] = 1.0f;
            D_004D5930[2] = 1.0f;
            D_004D5930[3] = 1.0f;
            D_004D5940[0] = 1.0f;
            D_004D5940[1] = 1.0f;
            D_004D5940[2] = 0.7976430058479309f;
            D_004D5940[3] = 0.0f;
            D_004D5950[0] = 1.0f;
            D_004D5950[1] = 0.9222670197486877f;
            D_004D5950[2] = 0.34179699420928955f;
            D_004D5950[3] = 0.0f;
            D_004D5960[0] = 1.0f;
            D_004D5960[1] = 0.7847639918327332f;
            D_004D5960[2] = 0.06054700165987015f;
            D_004D5960[3] = 0.04062499850988388f;
            D_004D5970[0] = 1.0f;
            D_004D5970[1] = 0.800000011920929f;
            D_004D5970[2] = 0.44999998807907104f;
            D_004D5970[3] = 1.0f;
            D_004D5980[0] = 1.0f;
            D_004D5980[1] = 0.3281260132789612f;
            D_004D5980[2] = 1.0f;
            D_004D5980[3] = 0.3539060056209564f;
            D_004D5990[0] = 1.0f;
            D_004D5990[1] = 1.0f;
            D_004D5990[2] = 1.0f;
            D_004D5990[3] = 1.0f;
            D_004D59A0[0] = 1.0f;
            D_004D59A0[1] = 1.0f;
            D_004D59A0[2] = 1.0f;
            D_004D59A0[3] = 1.0f;
            D_004D59B0[0] = 1.0f;
            D_004D59B0[1] = 0.8613290190696716f;
            D_004D59B0[2] = 0.38124799728393555f;
            D_004D59B0[3] = 0.0f;
            D_004D59C0[0] = 1.0f;
            D_004D59C0[1] = 1.0f;
            D_004D59C0[2] = 1.0f;
            D_004D59C0[3] = 1.0f;
            D_004D59D0[0] = 1.0f;
            D_004D59D0[1] = 0.3244380056858063f;
            D_004D59D0[2] = 1.0f;
            D_004D59D0[3] = 0.0f;
            D_004D59E0[0] = 1.0f;
            D_004D59E0[1] = 1.0f;
            D_004D59E0[2] = 1.0f;
            D_004D59E0[3] = 1.0f;
            D_004D59F0[0] = 1.0f;
            D_004D59F0[1] = 1.0f;
            D_004D59F0[2] = 0.0f;
            D_004D59F0[3] = 0.0f;
            D_004D5A00[0] = 0.7007060050964355f;
            D_004D5A00[1] = 0.0f;
            D_004D5A00[2] = 0.0f;
            D_004D5A00[3] = 0.0f;
            D_004D5A10[0] = 1.0f;
            D_004D5A10[1] = 0.7828530073165894f;
            D_004D5A10[2] = 0.06140600144863129f;
            D_004D5A10[3] = 0.04146299883723259f;
            D_004D5A20[0] = 1.0f;
            D_004D5A20[1] = 0.32487601041793823f;
            D_004D5A20[2] = 1.0f;
            D_004D5A20[3] = 0.35280099511146545f;
            D_004D5A30[0] = 1.0f;
            D_004D5A30[1] = 1.0f;
            D_004D5A30[2] = 0.7977359890937805f;
            D_004D5A30[3] = 0.0f;
            D_004D5A40[0] = 1.0f;
            D_004D5A40[1] = 0.4937489926815033f;
            D_004D5A40[2] = 1.0f;
            D_004D5A40[3] = 0.49179700016975403f;
            D_004D5A50[0] = 1.0f;
            D_004D5A50[1] = 1.0f;
            D_004D5A50[2] = 1.0f;
            D_004D5A50[3] = 1.0f;
            D_004D5A60[0] = 1.0f;
            D_004D5A60[1] = 0.800000011920929f;
            D_004D5A60[2] = 1.0f;
            D_004D5A60[3] = 0.800000011920929f;
            D_004D5A70[0] = 1.0f;
            D_004D5A70[1] = 1.0f;
            D_004D5A70[2] = 0.0f;
            D_004D5A70[3] = 0.0f;
            D_004D5A80[0] = 1.0f;
            D_004D5A80[1] = 1.0f;
            D_004D5A80[2] = 0.0f;
            D_004D5A80[3] = 0.0f;
            D_004D5A90[0] = 1.0f;
            D_004D5A90[1] = 1.0f;
            D_004D5A90[2] = 0.0f;
            D_004D5A90[3] = 0.0f;
            D_004D5AA0[0] = 1.0f;
            D_004D5AA0[1] = 0.3273420035839081f;
            D_004D5AA0[2] = 1.0f;
            D_004D5AA0[3] = 0.35390499234199524f;
            D_004D5AB0[0] = 1.0f;
            D_004D5AB0[1] = 1.0f;
            D_004D5AB0[2] = 0.061000000685453415f;
            D_004D5AB0[3] = 0.039000000804662704f;
            D_004D5AC0[0] = 1.0f;
            D_004D5AC0[1] = 1.0f;
            D_004D5AC0[2] = 0.7999979853630066f;
            D_004D5AC0[3] = 0.0f;
            D_004D5AD0[0] = 1.0f;
            D_004D5AD0[1] = 0.9589840173721313f;
            D_004D5AD0[2] = 0.6143789887428284f;
            D_004D5AD0[3] = 0.0f;
            D_004D5AE0[0] = 1.0f;
            D_004D5AE0[1] = 0.9285150170326233f;
            D_004D5AE0[2] = 0.3399839997291565f;
            D_004D5AE0[3] = 0.0f;
            D_004D5AF0[0] = 1.0f;
            D_004D5AF0[1] = 0.8738250136375427f;
            D_004D5AF0[2] = 0.24931700527668f;
            D_004D5AF0[3] = 0.017578000202775f;
            D_004D5B00[0] = 1.0f;
            D_004D5B00[1] = 0.7843739986419678f;
            D_004D5B00[2] = 0.06132800132036209f;
            D_004D5B00[3] = 0.03945299983024597f;
            D_004D5B10[0] = 1.0f;
            D_004D5B10[1] = 0.0f;
            D_004D5B10[2] = 1.0f;
            D_004D5B10[3] = 0.0f;
            D_004D5B20[0] = 1.0f;
            D_004D5B20[1] = 1.0f;
            D_004D5B20[2] = 0.0f;
            D_004D5B20[3] = 0.0f;
            *(char*)&D_004A5530 = -1;
            D_004A5530 = (D_004A5530 & 0xFF) | 0xFFFFFF00u;
            cAngerFX_aggression4Colour[0] = 1.0f;
            cAngerFX_aggression4Colour[1] = 1.0f;
            cAngerFX_aggression4Colour[2] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_21[3];
            cAngerFX_aggression4Colour[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_21[3];
            cAngerFX_aggression3Colour[0] = 1.0f;
            cAngerFX_aggression3Colour[1] = 1.0f;
            cAngerFX_aggression3Colour[2] = 0.5f;
            cAngerFX_aggression3Colour[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_21[3];
            cAngerFX_aggression2Colour[0] = 1.0f;
            cAngerFX_aggression2Colour[1] = 1.0f;
            cAngerFX_aggression2Colour[2] = 1.0f;
            cAngerFX_aggression2Colour[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_21[3];
            cAngerFX_aggressionLowColour[0] = 1.0f;
            cAngerFX_aggressionLowColour[1] = 1.0f;
            cAngerFX_aggressionLowColour[2] = 1.0f;
            cAngerFX_aggressionLowColour[3] = 1.0f;
            D_004A553C = 0;
            D_004A5538 = 0;
            initE(kWPR_MusicTrigger, 0);
            initE(kWPR_Mix, 1);
            initE(kWPR_Ambience, 2);
            initE(kWPR_Speech, 3);
            initE(kWPR_Camera, 4);
            initE(kWPR_Fog, 5);
            initE(kWPR_LightGlow, 6);
            initE(kWPR_ScreenTint, 7);
            initE(kWPR_SkyBox, 8);
            initE(kWPR_Sun, 9);
            initE(kWPR_Surface, 10);
            initE(kWPR_Lighting, 11);
            initE(kWPR_Weather, 12);
            initE(kWPR_Danger, 13);
            new (vertlist) sWlAvElem[2048];
            new (collisionvertlist) sWlAvElem[64];
            new (cAvalanche_m_activeNodes) sWlFx[64];
            kBeamPulseRate = 6.283186f;
            new (cRenderStateMan_m_state) sWlRsm[8];
            D_004A55B4 = 0;
            cRenderStateMan_m_customIrradiance = 0;
            D_004FAAF0[0] = 1.0f;
            D_004FAAF0[1] = 0.55f;
            D_004FAAF0[2] = 0.535f;
            D_004FAAF0[3] = 0.55f;
            __builtin_memcpy(ColourScale, D_004D5870, 16);
            D_004FAB10[0] = 1.0f;
            D_004FAB10[1] = 1.0f;
            D_004FAB10[2] = 1.0f;
            D_004FAB10[3] = 1.0f;
            __builtin_memcpy(D_004FAB20, D_004D5880, 16);
            D_004FAB30[0] = 1.0f;
            D_004FAB30[1] = 1.0f;
            D_004FAB30[2] = 1.0f;
            D_004FAB30[3] = 1.0f;
            __builtin_memcpy(D_004FAB40, D_004D5890, 16);
            kSplashScreenCenter = 320.0f;
            D_004A55BC = 240.0f;
            setCol(D_004FAB50, 1.0f, sWlV3(1.0f, 1.0f, 0.5f));
            __builtin_memcpy(D_004FAB60, cfm_sav_Render_Halo_SUN_kSunColour_21, 16);
            D_004FAB70[0] = 1.0f;
            D_004FAB70[1] = 1.0f;
            D_004FAB70[2] = 1.0f;
            D_004FAB70[3] = 0.0f;
            __builtin_memcpy(kLens0Colour, cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_21, 16);
            D_004FAB90[0] = 1.0f;
            D_004FAB90[1] = 1.0f;
            D_004FAB90[2] = 1.0f;
            D_004FAB90[3] = 0.0f;
            __builtin_memcpy(kLens1Colour, cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_21, 16);
            D_004FABB0[0] = 1.0f;
            D_004FABB0[1] = 1.0f;
            D_004FABB0[2] = 1.0f;
            D_004FABB0[3] = 0.0f;
            __builtin_memcpy(kLens2Colour, cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_21, 16);
            D_004FABD0[0] = 1.0f;
            D_004FABD0[1] = 1.0f;
            D_004FABD0[2] = 1.0f;
            D_004FABD0[3] = 0.0f;
            __builtin_memcpy(kLens3Colour, cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_21, 16);
            D_004FABF0[0] = 1.0f;
            D_004FABF0[1] = 1.0f;
            D_004FABF0[2] = 1.0f;
            D_004FABF0[3] = 0.0f;
            __builtin_memcpy(kLens4Colour, cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_21, 16);
            D_004FAC10[0] = 1.0f;
            D_004FAC10[1] = 1.0f;
            D_004FAC10[2] = 1.0f;
            D_004FAC10[3] = 0.0f;
            __builtin_memcpy(kLens5Colour, D_004D5810, 16);
            D_004FAC30[0] = 1.0f;
            D_004FAC30[1] = 1.0f;
            D_004FAC30[2] = 1.0f;
            D_004FAC30[3] = 0.0f;
            __builtin_memcpy(D_004FAC40, D_004D5820, 16);
            D_004FAC50[0] = 1.0f;
            D_004FAC50[1] = 1.0f;
            D_004FAC50[2] = 1.0f;
            D_004FAC50[3] = 0.0f;
            __builtin_memcpy(D_004FAC60, D_004D5830, 16);
            D_004FAC70[0] = 1.0f;
            D_004FAC70[1] = 1.0f;
            D_004FAC70[2] = 1.0f;
            D_004FAC70[3] = 0.0f;
            __builtin_memcpy(D_004FAC80, D_004D5840, 16);
        } else {
            if (cAvalanche_m_activeNodes != 0) {
                sWlFx* avalancheNode = cRenderStateMan_m_state_end;
                if (cAvalanche_m_activeNodes != cRenderStateMan_m_state_end) {
                    do {
                        avalancheNode--;
                        _$_20tActiveAvalancheNode(avalancheNode, 0);
                    } while (avalancheNode != cAvalanche_m_activeNodes);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", getIdentityMatrixPtr);
#ifdef SKIP_ASM
extern t4Matrix t4mat_Identity;

/**
 * Returns the identity matrix t4mat_Identity.
 *
 * Nothing in the retail code references it.
 *
 * @return pointer to t4mat_Identity
 */
extern "C" void* getIdentityMatrixPtr()
{
    return &t4mat_Identity;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", func_002F7A60);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Nothing in the retail code references it.
 */
extern "C" void func_002F7A60(void) {

}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", tParticleEmitter_tParticleEmitter__FPv);
#ifdef SKIP_ASM
/**
 * Constructs a particle emitter; there is nothing to initialise.
 *
 * The cStaticEmitter and cDynamicEmitter constructors build their embedded emitter (+0x10, +0x20) with it, and
 * cBoardSparkFX's a new 336-byte "Board_Spark_Emitter" before tParticleEmitter_randomize.
 */
tParticleEmitter::tParticleEmitter()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cBoardWakeFX_IsWakeActive);
#ifdef SKIP_ASM
/**
 * Returns whether the wake has any lines (mNumWakeLines, +0x4, greater than 0).
 *
 * Nothing in the retail code references it.
 *
 * @return true when mNumWakeLines (+0x4) > 0, else false
 */
bool cBoardWakeFX::IsWakeActive()
{
    return (mNumWakeLines) > 0;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cBoardWakeFX_GetChunkySprayVelocity);
#ifdef SKIP_ASM
/**
 * Returns the wake's chunky-spray velocity: the 16-byte vector (lq/sq) mWakeLines[mCurrentWakeLine].mVel[mWakeLineSegs - 1],
 * i.e. the newest segment's velocity row of the current wake line (0x70-byte lines from mWakeLines).
 *
 * The preview's GetChunkySprayVelocity__12cBoardWakeFX has the same body. Nothing in the retail code references this copy.
 *
 * @param out  receives the velocity (the hidden t4Vector result)
 * @param arg1  the board wake effect
 * @return @p out
 */
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
extern "C" long long *cBoardWakeFX_GetChunkySprayVelocity(long long *out, cBoardWakeFX* arg1) {
    *out = *(long long*)&arg1->mWakeLines[arg1->mCurrentWakeLine].mVel[arg1->mWakeLineSegs - 1];
    return out;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cBoardWakeFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cBoardWakeFX_readFromReplayFrame, which forwards to the cBoardWakeFX function cBoardWakeFX_reset.
 * Nothing in the retail code references it.
 */
extern "C" void cBoardWakeFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cBoardWakeFX_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cBoardWakeFX_reset();

/**
 * Calls cBoardWakeFX_reset, passing its argument registers through untouched.
 *
 * cBoardWakeFX_reset sits between the cBoardWakeFX destructor and update, where On Tour
 * declares reset. Nothing in the retail code references it.
 */
extern "C" void cBoardWakeFX_readFromReplayFrame(void) {
    cBoardWakeFX_reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cBoardSparkFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cBoardSparkFX_readFromReplayFrame, which forwards to the cBoardSparkFX function cBoardSparkFX_reset.
 * Nothing in the retail code references it.
 */
extern "C" void cBoardSparkFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cBoardSparkFX_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cBoardSparkFX_reset();

/**
 * Calls cBoardSparkFX_reset, passing its argument registers through untouched.
 *
 * cBoardSparkFX_reset sits between the cBoardSparkFX destructor and update, where On
 * Tour declares reset. Nothing in the retail code references it.
 */
extern "C" void cBoardSparkFX_readFromReplayFrame(void) {
    cBoardSparkFX_reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cBoardTrailFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cBoardTrailFX_readFromReplayFrame, which forwards to the cBoardTrailFX function cBoardTrailFX_reset. Nothing in the
 * retail code references it.
 */
extern "C" void cBoardTrailFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cBoardTrailFX_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cBoardTrailFX_reset();

/**
 * Calls cBoardTrailFX_reset, passing its argument registers through untouched.
 *
 * Nothing in the retail code references it.
 */
extern "C" void cBoardTrailFX_readFromReplayFrame(void) {
    cBoardTrailFX_reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAngerFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cAngerFX_readFromReplayFrame, which forwards to the cAngerFX function cAngerFX_clearViewState. Nothing in the retail code
 * references it.
 */
extern "C" void cAngerFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAngerFX_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cAngerFX_clearViewState();

/**
 * Calls cAngerFX_clearViewState, passing its argument registers through untouched.
 *
 * cAngerFX_clearViewState is the cAngerFX function after its constructor and destructor. Nothing in the retail code references
 * it.
 */
extern "C" void cAngerFX_readFromReplayFrame(void) {
    cAngerFX_clearViewState();
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cPlayerIndicatorFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cPlayerIndicatorFX_readFromReplayFrame, which forwards to the cPlayerIndicatorFX function
 * cPlayerIndicatorFX_reset. Nothing in the retail code references it.
 */
extern "C" void cPlayerIndicatorFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cPlayerIndicatorFX_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cPlayerIndicatorFX_reset();

/**
 * Calls cPlayerIndicatorFX_reset, passing its argument registers through untouched.
 *
 * cPlayerIndicatorFX_reset sits between the cPlayerIndicatorFX destructor and update,
 * where On Tour declares reset. Nothing in the retail code references it.
 */
extern "C" void cPlayerIndicatorFX_readFromReplayFrame(void) {
    cPlayerIndicatorFX_reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAirStreamerFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cAirStreamerFX_readFromReplayFrame, which forwards to the cAirStreamerFX function cAirStreamerFX_reset.
 * Nothing in the retail code references it.
 */
extern "C" void cAirStreamerFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAirStreamerFX_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cAirStreamerFX_reset();

/**
 * Calls cAirStreamerFX_reset, passing its argument registers through untouched.
 *
 * cAirStreamerFX_reset sits between the cAirStreamerFX destructor and update, where On
 * Tour declares reset. Nothing in the retail code references it.
 */
extern "C" void cAirStreamerFX_readFromReplayFrame(void) {
    cAirStreamerFX_reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cPunchFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cPunchFX_readFromReplayFrame, which forwards to the cPunchFX function cPunchFX_reset. Nothing in the
 * retail code references it.
 */
extern "C" void cPunchFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cPunchFX_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cPunchFX_reset();

/**
 * Calls cPunchFX_reset, passing its argument registers through untouched.
 *
 * cPunchFX_reset sits between the cPunchFX destructor and update, where On Tour
 * declares reset. Nothing in the retail code references it.
 */
extern "C" void cPunchFX_readFromReplayFrame(void) {
    cPunchFX_reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", func_002F7BC8);
#ifdef SKIP_ASM
/**
 * Returns @p arg0 + 4.
 *
 * Nothing in the retail code references it.
 *
 * @param arg0  the base address
 * @return @p arg0 + 4
 */
extern "C" int func_002F7BC8(int arg0) {
    return arg0 + 4;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cLensFxMan_SetNumViews);
#ifdef SKIP_ASM
/**
 * Sets the lens effect manager's view count (+0x6490).
 *
 * The lens code reads it as the number of views to process. Nothing in the retail code references it.
 *
 * @param numViews  the number of views
 */
void cLensFxMan::SetNumViews(int numViews)
{
    mNumViews = numViews;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cLensFxMan_Lock);
#ifdef SKIP_ASM
/**
 * Sets the lens effect manager's lock flag (+0x6494).
 *
 * cGame_renderLightHalos sets the same flag to 1 while it adds and renders halos and back to 0 after. Nothing in the
 * retail code references it.
 *
 * @param locked  the flag
 */
void cLensFxMan::Lock(int locked)
{
    mbLocked = locked;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cReplay_isRecording);
#ifdef SKIP_ASM
/**
 * Returns whether the replay is recording (State is kGameRecording).
 *
 * cVisualEffectsMan_commonUpdate calls it on the game's Replay: lightning is enabled when the state is 1 or this
 * returns true.
 *
 * @return true when the state is 0 (kGameRecording), else false
 */
bool cReplay::isRecording() const
{
    return State == kGameRecording;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cVisualEffect__cVisualEffect);
#ifdef SKIP_ASM
extern void* cVisualEffect_vtbl[];
void operator_delete(int*);

/**
 * Destroys a visual effect: re-installs the base vtable cVisualEffect_vtbl and frees the object when bit 0 of @p flags is set.
 *
 * It is the destructor slot of cVisualEffect_vtbl, whose next slots are cVisualEffect_update__FPv, cVisualEffect_render__FPv and
 * cVisualEffect_deferredRender__FPv.
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
extern "C" void cVisualEffect__cVisualEffect(cVisualEffect* self, int flags)
{
    *(void***)self = cVisualEffect_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cVisualEffect_update__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base visual effect's per-frame update.
 *
 * It is the slot after the destructor in cVisualEffect_vtbl and in the effect vtables built on it (cLightGlow_vtbl and others).
 */
void cVisualEffect::update()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cVisualEffect_render__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base visual effect's render.
 *
 * It is the slot after cVisualEffect_update__FPv in cVisualEffect_vtbl and in the effect vtables built on it.
 */
void cVisualEffect::render()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cVisualEffect_deferredRender__FPv);
#ifdef SKIP_ASM
/**
 * Draws nothing: cVisualEffect's deferredRender has an empty body.
 */
void cVisualEffect::deferredRender()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_cAvalanche);
#ifdef SKIP_ASM
extern void* cAvalanche_vtbl[];

/**
 * Constructs an avalanche manager: installs cAvalanche_vtbl and runs init; the out-of-line copy of the inline
 * cAvalanche constructor.
 *
 * Nothing in the retail code references it.
 *
 * @return @p self
 */
extern "C" void* cAvalanche_cAvalanche(cAvalanche* self)
{
    VPTR_AT(self, 0) = cAvalanche_vtbl;
    self->cAvalanche::init();
    return ((void*)self);
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_Enable);
#ifdef SKIP_ASM
extern int cAvalanche_m_Enable;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Enable.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Enable
 */
extern "C" int *cAvalanche_Enable(void) {
    return &cAvalanche_m_Enable;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_Recalc);
#ifdef SKIP_ASM
extern int cAvalanche_m_Recalc;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Recalc.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Recalc
 */
extern "C" int *cAvalanche_Recalc(void) {
    return &cAvalanche_m_Recalc;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_Brightness);
#ifdef SKIP_ASM
extern int cAvalanche_m_Brightness;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Brightness (the word after cAvalanche_m_Recalc).
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Brightness
 */
extern "C" int *cAvalanche_Brightness(void) {
    return &cAvalanche_m_Brightness;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_UseLightMapColour);
#ifdef SKIP_ASM
extern int cAvalanche_m_UseLightMapColour;

/**
 * Returns the address of the avalanche setting cAvalanche_m_UseLightMapColour.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_UseLightMapColour
 */
extern "C" int *cAvalanche_UseLightMapColour(void) {
    return &cAvalanche_m_UseLightMapColour;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_UseEndColour);
#ifdef SKIP_ASM
extern int cAvalanche_m_UseEndColour;

/**
 * Returns the address of the avalanche setting cAvalanche_m_UseEndColour.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_UseEndColour
 */
extern "C" int *cAvalanche_UseEndColour(void) {
    return &cAvalanche_m_UseEndColour;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_SquareLerp);
#ifdef SKIP_ASM
extern int cAvalanche_m_SquareLerp;

/**
 * Returns the address of the avalanche setting cAvalanche_m_SquareLerp.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_SquareLerp
 */
extern "C" int *cAvalanche_SquareLerp(void) {
    return &cAvalanche_m_SquareLerp;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_Save);
#ifdef SKIP_ASM
extern int cAvalanche_m_Save;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Save.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Save
 */
extern "C" int *cAvalanche_Save(void) {
    return &cAvalanche_m_Save;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_Load);
#ifdef SKIP_ASM
extern int cAvalanche_m_Load;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Load.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Load
 */
extern "C" int *cAvalanche_Load(void) {
    return &cAvalanche_m_Load;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_MinImpactVelocity);
#ifdef SKIP_ASM
extern int cAvalanche_m_MinImpactVelocity;

/**
 * Returns the address of the avalanche setting cAvalanche_m_MinImpactVelocity.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_MinImpactVelocity
 */
extern "C" int *cAvalanche_MinImpactVelocity(void) {
    return &cAvalanche_m_MinImpactVelocity;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_RenderEmitters);
#ifdef SKIP_ASM
extern int cAvalanche_m_RenderEmitters;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RenderEmitters.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RenderEmitters
 */
extern "C" int *cAvalanche_RenderEmitters(void) {
    return &cAvalanche_m_RenderEmitters;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_RenderLines);
#ifdef SKIP_ASM
extern int cAvalanche_m_RenderLines;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RenderLines (the word before cAvalanche_m_Trigger).
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RenderLines
 */
extern "C" int *cAvalanche_RenderLines(void) {
    return &cAvalanche_m_RenderLines;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_Trigger);
#ifdef SKIP_ASM
extern int cAvalanche_m_Trigger;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Trigger.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Trigger
 */
extern "C" int *cAvalanche_Trigger(void) {
    return &cAvalanche_m_Trigger;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_Update);
#ifdef SKIP_ASM
extern int cAvalanche_m_Update;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Update.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Update
 */
extern "C" int *cAvalanche_Update(void) {
    return &cAvalanche_m_Update;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_UpdateTimeStep);
#ifdef SKIP_ASM
extern int cAvalanche_m_UpdateTimeStep;

/**
 * Returns the address of the avalanche setting cAvalanche_m_UpdateTimeStep.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_UpdateTimeStep
 */
extern "C" int *cAvalanche_UpdateTimeStep(void) {
    return &cAvalanche_m_UpdateTimeStep;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_RotationalVelocityScale);
#ifdef SKIP_ASM
extern int cAvalanche_m_RotationalVelocityScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RotationalVelocityScale.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RotationalVelocityScale
 */
extern "C" int *cAvalanche_RotationalVelocityScale(void) {
    return &cAvalanche_m_RotationalVelocityScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_RandomBounceChance);
#ifdef SKIP_ASM
extern int cAvalanche_m_RandomBounceChance;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RandomBounceChance.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RandomBounceChance
 */
extern "C" int *cAvalanche_RandomBounceChance(void) {
    return &cAvalanche_m_RandomBounceChance;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_RandomBounceVelocityScaleXY);
#ifdef SKIP_ASM
extern int cAvalanche_m_RandomBounceVelocityScaleXY;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RandomBounceVelocityScaleXY.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RandomBounceVelocityScaleXY
 */
extern "C" int *cAvalanche_RandomBounceVelocityScaleXY(void) {
    return &cAvalanche_m_RandomBounceVelocityScaleXY;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_RandomBounceVelocityScaleZ);
#ifdef SKIP_ASM
extern int cAvalanche_m_RandomBounceVelocityScaleZ;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RandomBounceVelocityScaleZ.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RandomBounceVelocityScaleZ
 */
extern "C" int *cAvalanche_RandomBounceVelocityScaleZ(void) {
    return &cAvalanche_m_RandomBounceVelocityScaleZ;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_RandomBounceVelocityScale);
#ifdef SKIP_ASM
extern int cAvalanche_m_RandomBounceVelocityScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RandomBounceVelocityScale.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RandomBounceVelocityScale
 */
extern "C" int *cAvalanche_RandomBounceVelocityScale(void) {
    return &cAvalanche_m_RandomBounceVelocityScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_AvalancheId);
#ifdef SKIP_ASM
extern int cAvalanche_m_AvalancheId;

/**
 * Returns the address of the avalanche setting cAvalanche_m_AvalancheId.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_AvalancheId
 */
extern "C" int *cAvalanche_AvalancheId(void) {
    return &cAvalanche_m_AvalancheId;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_Gravity);
#ifdef SKIP_ASM
extern int cAvalanche_m_Gravity;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Gravity.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Gravity
 */
extern "C" int *cAvalanche_Gravity(void) {
    return &cAvalanche_m_Gravity;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_VelocityDamping);
#ifdef SKIP_ASM
extern int cAvalanche_m_VelocityDamping;

/**
 * Returns the address of the avalanche setting cAvalanche_m_VelocityDamping (the word between cAvalanche_m_Gravity and
 * cAvalanche_m_NormalVelocityScale).
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_VelocityDamping
 */
extern "C" int *cAvalanche_VelocityDamping(void) {
    return &cAvalanche_m_VelocityDamping;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_NormalVelocityScale);
#ifdef SKIP_ASM
extern int cAvalanche_m_NormalVelocityScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_NormalVelocityScale.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_NormalVelocityScale
 */
extern "C" int *cAvalanche_NormalVelocityScale(void) {
    return &cAvalanche_m_NormalVelocityScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_ForwardVelocityScale);
#ifdef SKIP_ASM
extern int cAvalanche_m_ForwardVelocityScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_ForwardVelocityScale (the word after cAvalanche_m_NormalVelocityScale).
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_ForwardVelocityScale
 */
extern "C" int *cAvalanche_ForwardVelocityScale(void) {
    return &cAvalanche_m_ForwardVelocityScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_NormalToForwardScale);
#ifdef SKIP_ASM
extern int cAvalanche_m_NormalToForwardScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_NormalToForwardScale.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_NormalToForwardScale
 */
extern "C" int *cAvalanche_NormalToForwardScale(void) {
    return &cAvalanche_m_NormalToForwardScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_MaxVelocity);
#ifdef SKIP_ASM
extern int cAvalanche_m_MaxVelocity;

/**
 * Returns the address of the avalanche setting cAvalanche_m_MaxVelocity.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_MaxVelocity
 */
extern "C" int *cAvalanche_MaxVelocity(void) {
    return &cAvalanche_m_MaxVelocity;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_Damping);
#ifdef SKIP_ASM
extern int cAvalanche_m_Damping;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Damping.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Damping
 */
extern "C" int *cAvalanche_Damping(void) {
    return &cAvalanche_m_Damping;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_NumParticles);
#ifdef SKIP_ASM
extern int cAvalanche_m_NumParticles;

/**
 * Returns the address of the avalanche setting cAvalanche_m_NumParticles.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_NumParticles
 */
extern "C" int *cAvalanche_NumParticles(void) {
    return &cAvalanche_m_NumParticles;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_DefaultSize);
#ifdef SKIP_ASM
extern int cAvalanche_m_DefaultSize;

/**
 * Returns the address of the avalanche setting cAvalanche_m_DefaultSize.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_DefaultSize
 */
extern "C" int *cAvalanche_DefaultSize(void) {
    return &cAvalanche_m_DefaultSize;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_PatchColourScale);
#ifdef SKIP_ASM
extern int cAvalanche_m_PatchColourScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_PatchColourScale.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_PatchColourScale
 */
extern "C" int *cAvalanche_PatchColourScale(void) {
    return &cAvalanche_m_PatchColourScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_PatchColourScale2);
#ifdef SKIP_ASM
extern int cAvalanche_m_PatchColourScale2;

/**
 * Returns the address of the avalanche setting cAvalanche_m_PatchColourScale2.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_PatchColourScale2
 */
extern "C" int *cAvalanche_PatchColourScale2(void) {
    return &cAvalanche_m_PatchColourScale2;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_Seed);
#ifdef SKIP_ASM
extern int cAvalanche_m_Seed;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Seed (the word before cAvalanche_m_avalancheList).
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Seed
 */
extern "C" int *cAvalanche_Seed(void) {
    return &cAvalanche_m_Seed;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_unresolve);
#ifdef SKIP_ASM
extern "C" void cAvalanche_reset();

/**
 * Calls cAvalanche_reset, passing its argument registers through untouched.
 *
 * Nothing in the retail code references it.
 */
extern "C" void cAvalanche_unresolve(void) {
    cAvalanche_reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_fileDataDeleteable);
#ifdef SKIP_ASM
extern int cAvalanche_m_fileDataDeleteable;

/**
 * Returns cAvalanche_m_fileDataDeleteable.
 *
 * Nothing in the retail code references it.
 *
 * @return the flag
 */
extern "C" int cAvalanche_fileDataDeleteable(void) {
    return cAvalanche_m_fileDataDeleteable;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAvalanche_isBadCookie);
#ifdef SKIP_ASM
extern int cAvalanche_m_badCookie;

/**
 * Returns cAvalanche_m_badCookie.
 *
 * Nothing in the retail code references it.
 *
 * @return the flag
 */
extern "C" int cAvalanche_isBadCookie(void) {
    return cAvalanche_m_badCookie;
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cSpeedBoostFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cSpeedBoostFX_readFromReplayFrame, which forwards to the cSpeedBoostFX function cSpeedBoostFX_reset.
 * Nothing in the retail code references it.
 */
extern "C" void cSpeedBoostFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cSpeedBoostFX_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cSpeedBoostFX_reset();

/**
 * Calls cSpeedBoostFX_reset, passing its argument registers through untouched.
 *
 * cSpeedBoostFX_reset sits between the cSpeedBoostFX destructor and update, where On
 * Tour declares reset. Nothing in the retail code references it.
 */
extern "C" void cSpeedBoostFX_readFromReplayFrame(void) {
    cSpeedBoostFX_reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cTrickBoostFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cTrickBoostFX_readFromReplayFrame, which forwards to the cTrickBoostFX function cTrickBoostFX_reset__FPv.
 * Nothing in the retail code references it.
 */
extern "C" void cTrickBoostFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cTrickBoostFX_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cTrickBoostFX_reset__FPv();

/**
 * Calls cTrickBoostFX_reset__FPv, passing its argument registers through untouched.
 *
 * cTrickBoostFX_reset__FPv sits between the cTrickBoostFX destructor and update, where
 * On Tour declares reset. Nothing in the retail code references it.
 */
extern "C" void cTrickBoostFX_readFromReplayFrame(void) {
    cTrickBoostFX_reset__FPv();
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cDynamicSprayFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Nothing in the retail code references it.
 */
extern "C" void cDynamicSprayFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cDynamicSprayFX_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Nothing in the retail code references it.
 */
extern "C" void cDynamicSprayFX_readFromReplayFrame(void) {

}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_17cPowerUpFXToggles);
#ifdef SKIP_ASM
/**
 * Destroys the "PowerUpFXToggles" visual effect (slot 1 of cPowerUpFXToggles_vtbl); it owns nothing (its tweak values
 * are statics), so this only frees the object when asked.
 */
cPowerUpFXToggles::~cPowerUpFXToggles()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cFogParticleMan__cFogParticleMan);
#ifdef SKIP_ASM
extern void* cFogParticleMan_vtbl[];
void operator_delete(int*);

/**
 * Destroys the fog particle manager.
 *
 * Stores its vtable cFogParticleMan_vtbl and frees the object when bit 0 of @p flags is set; there is nothing else to release.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cFogParticleMan__cFogParticleMan(cFogParticleMan* self, int flags)
{
    VPTR_OF(cFogParticleMan, self) = cFogParticleMan_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_18cPS2FogParticleMan);
#ifdef SKIP_ASM
/**
 * Destroys the PS2 fog particle manager: the 256 sprites need no cleanup, so only the base destructor runs.
 */
cPS2FogParticleMan::~cPS2FogParticleMan()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_14cSplashToggles);
#ifdef SKIP_ASM
/**
 * Destroys the "SplashToggles" visual effect (slot 1 of cSplashToggles_vtbl); it owns nothing (its tweak values are
 * statics), so this only frees the object when asked.
 */
cSplashToggles::~cSplashToggles()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cAttachedEmitterFX_ShouldDisableSnowTrailSpray);
#ifdef SKIP_ASM
/**
 * Returns @p arg0's mDisableSnowTrailSpray (set while an emitter sits on attach point 25).
 *
 * Nothing in the retail code references it.
 *
 * @return the value
 */
int cAttachedEmitterFX::ShouldDisableSnowTrailSpray()
{
    return (mDisableSnowTrailSpray);
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAttachedEmitterFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Nothing in the retail code references it.
 */
extern "C" void cAttachedEmitterFX_writeToReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cAttachedEmitterFX_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Nothing in the retail code references it.
 */
extern "C" void cAttachedEmitterFX_readFromReplayFrame(void) {

}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cTransitionMan_IsTransitionActive);
#ifdef SKIP_ASM
/**
 * Returns whether a transition is playing (+0x44) of a screen transition manager.
 *
 * It reads the flag cTransitionMan_StartTransition sets to 1 when it starts and checks to end a running one. Nothing in
 * the retail code references it.
 *
 * @return the playing flag
 */
int cTransitionMan::IsTransitionActive()
{
    return (mbPlayingTransition);
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cTransitionMan_IsWaitingForScreenGrab);
#ifdef SKIP_ASM
/**
 * Returns whether the manager is still requesting its screen grab (+0x64) of a screen transition manager.
 *
 * It reads the flag cTransitionMan_StartTransition sets with a screen grab, right after the using-screen-grab flag
 * (+0x60). Nothing in the retail code references it.
 *
 * @return the requesting flag
 */
int cTransitionMan::IsWaitingForScreenGrab()
{
    return (mRequestingScreenGrab);
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cTransitionMan_GetTransitionInitiator);
#ifdef SKIP_ASM
/**
 * Returns the initiator of the current transition (+0x78) of a screen transition manager.
 *
 * It reads the initiator cTransitionMan_StartTransition stores. Nothing in the retail code references it.
 *
 * @return the initiator
 */
int cTransitionMan::GetTransitionInitiator()
{
    return (mCurrentInitiator);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cTransitionMan_GetViewIndex__FPv);
#ifdef SKIP_ASM
/**
 * Returns the view index the manager serves (+0x74) of a screen transition manager.
 *
 * It reads the view index cTransitionMan_cTransitionMan stores. It is the slot after cTransitionMan_IsTransitionPending in the
 * cTransitionMan script-object vtable cTransitionMan_cScriptObjTransition_vtbl.
 *
 * @return the view index
 */
int cTransitionMan::GetViewIndex()
{
    return mViewIndex;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cTransitionMan_IsUsingTexture);
#ifdef SKIP_ASM
/**
 * Returns whether the transition uses the screen grab texture (+0x60) of a screen transition manager.
 *
 * It reads the useScreenGrab flag cTransitionMan_StartTransition stores. Nothing in the retail code references it.
 *
 * @return the flag
 */
int cTransitionMan::IsUsingTexture()
{
    return (mUsingScreenGrab);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cTransitionObj__cTransitionObj);
#ifdef SKIP_ASM
extern void* cTransitionObj_vtbl[];
extern "C" void cTransitionObj_operator_delete(void* p);

/**
 * Destroys a screen transition object and returns its buffer to the pool.
 *
 * Sets the vtable at +0x0 to cTransitionObj_vtbl and, when bit 0 of @p flags is set, gives the memory back with cTransitionObj_operator_delete
 * instead of the global operator delete.
 *
 * @param flags  g++ in-charge flags; bit 0 frees the object
 */
extern "C" void cTransitionObj__cTransitionObj(void* self, int flags)
{
    *(void***)self = cTransitionObj_vtbl;
    if (flags & 1) {
        cTransitionObj_operator_delete(self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cFade_TObj__cFade_TObj);
#ifdef SKIP_ASM
extern void* cTransitionObj_vtbl[];
extern "C" void cTransitionObj_operator_delete(void* p);

/**
 * Destroys a fade transition object: stores the base vtable (cTransitionObj_vtbl), then releases its slot when asked to.
 *
 * Release goes through cTransitionObj_operator_delete(), which clears the in-use flag of the matching slot in a 4-entry static
 * pool (cTransitionObj_mBuffer) instead of freeing heap memory.
 *
 * @param flags  g++ destructor flags; bit 0 set releases the object
 */
extern "C" void cFade_TObj__cFade_TObj(cFade_TObj* self, int flags)
{
    *(void***)self = cTransitionObj_vtbl;
    if (flags & 1) {
        cTransitionObj_operator_delete(self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cFade_TObj_cFade_TObj);
#ifdef SKIP_ASM

extern void* cFade_TObj_vtbl[];
void cTransitionObj_cTransitionObj(void* self);

/**
 * Constructs a fade transition object of a colour.
 *
 * Runs the transition object constructor cTransitionObj_cTransitionObj, installs cFade_TObj_vtbl and stores @p colour (a, r, g, b) at +0x4.
 * Nothing in the retail code references it.
 *
 * @param colour  the fade colour
 * @return @p self
 */
extern "C" void* cFade_TObj_cFade_TObj(cFade_TObj* self, tARGB colour)
{
    cTransitionObj_cTransitionObj(self);
    *(void***)self = cFade_TObj_vtbl;
    *(&self->mColour) = colour;
    return ((void*)self);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cWipe_TObj__cWipe_TObj);
#ifdef SKIP_ASM
extern void* cTransitionObj_vtbl[];
extern "C" void cTransitionObj_operator_delete(void* p);

/**
 * Destroys a wipe transition object: stores the base vtable (cTransitionObj_vtbl), then releases its slot when asked to.
 *
 * Release goes through cTransitionObj_operator_delete(), which clears the in-use flag of the matching slot in a 4-entry static
 * pool (cTransitionObj_mBuffer) instead of freeing heap memory.
 *
 * @param flags  g++ destructor flags; bit 0 set releases the object
 */
extern "C" void cWipe_TObj__cWipe_TObj(cWipe_TObj* self, int flags)
{
    *(void***)self = cTransitionObj_vtbl;
    if (flags & 1) {
        cTransitionObj_operator_delete(self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCircle_TObj__cCircle_TObj);
#ifdef SKIP_ASM
extern void* cTransitionObj_vtbl[];
extern "C" void cTransitionObj_operator_delete(void* p);

/**
 * Destroys a circle transition object: stores the base vtable (cTransitionObj_vtbl), then releases its slot when asked
 * to.
 *
 * Release goes through cTransitionObj_operator_delete(), which clears the in-use flag of the matching slot in a 4-entry static
 * pool (cTransitionObj_mBuffer) instead of freeing heap memory.
 *
 * @param flags  g++ destructor flags; bit 0 set releases the object
 */
extern "C" void cCircle_TObj__cCircle_TObj(cCircle_TObj* self, int flags)
{
    *(void***)self = cTransitionObj_vtbl;
    if (flags & 1) {
        cTransitionObj_operator_delete(self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_16cSnowfallToggles);
#ifdef SKIP_ASM
/**
 * Destroys the "SnowfallToggles" visual effect (slot 1 of cSnowfallToggles_vtbl); it owns nothing (its tweak values
 * are statics), so this only frees the object when asked.
 */
cSnowfallToggles::~cSnowfallToggles()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cSnowFall_writeToReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Writes nothing to the replay frame: cSnowFall's writeToReplayFrame has an empty body.
 */
void cSnowFall::writeToReplayFrame(cBxReplayFrame*)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", testBit64);
#ifdef SKIP_ASM
/**
 * Returns whether bit @p n of the 64-bit word at @p bits is set.
 *
 * Nothing in the retail code references it.
 *
 * @param bits  the 64-bit flag word
 * @param n  the bit number, 0..63
 * @return true when the bit is set, else false
 */
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
extern "C" bool testBit64(unsigned long* bits, int n)
{
    unsigned long mask = (unsigned long)1 << n;
    return (*bits & mask) != 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_11cBoardTrail);
#ifdef SKIP_ASM
/**
 * Destroys the "BoardTrail" visual effect (slot 1 of cBoardTrail_vtbl); it owns nothing (its tweak values are
 * statics), so this only frees the object when asked.
 */
cBoardTrail::~cBoardTrail()
{
}
#endif

extern "C" void* cObjNode__cObjNode(void* self) __asm__("_$_8cObjNode");

//100%
INCLUDE_ASM("visualfx/worldlightman", cCutSceneTransitionMan__cCutSceneTransitionMan__FPv);
#ifdef SKIP_ASM
/**
 * Destroys the cut-scene transition manager through the cObjNode destructor.
 *
 * Only @p self is declared here; any further argument the caller passed (such as destructor flags) reaches
 * cObjNode__cObjNode() unchanged in its register.
 *
 * @return the result of cObjNode__cObjNode()
 */
void* cCutSceneTransitionMan__cCutSceneTransitionMan(void* vself)
{
    cCutSceneTransitionMan* self = (cCutSceneTransitionMan*)vself;
    return cObjNode__cObjNode(self);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cCutSceneTransitionMan_GetCurrentState);
#ifdef SKIP_ASM
/**
 * Returns the state (+0x10) of a cut-scene transition manager.
 *
 * The state is the one cCutSceneTransitionMan_StartCutScene switches on (0 regular, 1 cut scene, 2 going out, 3 going
 * in). Nothing in the retail code references it.
 *
 * @return the state
 */
int cCutSceneTransitionMan::GetCurrentState()
{
    return (mCurrentState);
}
#endif
//100%
INCLUDE_ASM("visualfx/worldlightman", cBoltOnFXInterface_BoltOnsHaveBeenUpdated);
#ifdef SKIP_ASM
/**
 * Stores 1 in the int at @p arg0: the out-of-line copy of the inline cBoltOnFXInterface::BoltOnsHaveBeenUpdated
 * (the int is the set's mDirty).
 *
 * Nothing in the retail code references it.
 *
 * @param arg0  the int to set
 */
extern "C" void cBoltOnFXInterface_BoltOnsHaveBeenUpdated(int *arg0) {
    *arg0 = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_10cLightGlow);
#ifdef SKIP_ASM
/**
 * Destroys the "LightGlow" visual effect (slot 1 of cLightGlow_vtbl); it owns nothing (its tweak values are statics),
 * so this only frees the object when asked.
 */
cLightGlow::~cLightGlow()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_9cDepthFog);
#ifdef SKIP_ASM
/**
 * Destroys the "DepthFog" visual effect (slot 1 of cDepthFog_vtbl); it owns nothing (its tweak values are statics),
 * so this only frees the object when asked.
 */
cDepthFog::~cDepthFog()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_10cHeightFog);
#ifdef SKIP_ASM
/**
 * Destroys the "HeightFog" visual effect (slot 1 of cHeightFog_vtbl); it owns nothing (its tweak values are statics),
 * so this only frees the object when asked.
 */
cHeightFog::~cHeightFog()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_7cShadow);
#ifdef SKIP_ASM
/**
 * Destroys the "Shadow" visual effect (slot 1 of cShadow_vtbl); it owns nothing (its tweak values are statics), so
 * this only frees the object when asked.
 */
cShadow::~cShadow()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_12cSnowSurface);
#ifdef SKIP_ASM
/**
 * Destroys the "SnowSurface" visual effect (slot 1 of cSnowSurface_vtbl); it owns nothing (its tweak values are
 * statics), so this only frees the object when asked.
 */
cSnowSurface::~cSnowSurface()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_6cFlags);
#ifdef SKIP_ASM
/**
 * Destroys the "Flags" visual effect (slot 1 of cFlags_vtbl); it owns nothing (its tweak values are statics), so this
 * only frees the object when asked.
 */
cFlags::~cFlags()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cVisualEffectsMan__cVisualEffectsMan);
#ifdef SKIP_ASM
extern void* cVisualEffectsMan_vtbl[];
void operator_delete(int*);

/**
 * Destroys the visual effects manager base: the out-of-line copy of the inline ~cVisualEffectsMan.
 *
 * Stores cVisualEffectsMan_vtbl back at +0x44 (the vptr) and frees the object when bit 0 of @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cVisualEffectsMan__cVisualEffectsMan(cVisualEffectsMan* self, int flags)
{
    VPTR_OF(cVisualEffectsMan, self) = cVisualEffectsMan_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cAIVisualEffectsMan__cAIVisualEffectsMan);
#ifdef SKIP_ASM
extern void* cAIVisualEffectsMan_vtbl[];
void operator_delete(int*);

/**
 * Destroys the AI-rider visual effects manager base.
 *
 * Stores cAIVisualEffectsMan_vtbl back at +0x4 (the vptr) and frees the object when bit 0 of @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAIVisualEffectsMan__cAIVisualEffectsMan(cAIVisualEffectsMan* self, int flags)
{
    VPTR_OF(cAIVisualEffectsMan, self) = cAIVisualEffectsMan_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

extern "C" void* func_002F6B88(int, int);

//99.38%
INCLUDE_ASM("visualfx/worldlightman", func_002F8370__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static constructors: func_002F6B88(1, 0xFFFF).
 *
 * It is listed in the global constructor table (with func_002F9818__FPv and func_002FAE18__FPv).
 *
 * @return nothing useful (func_002F6B88 returns void)
 */
void* func_002F8370(void* self)
{
    return func_002F6B88(1, 0xffff);
}
#endif

extern "C" void* func_002F6B88(int, int);

//99.38%
INCLUDE_ASM("visualfx/worldlightman", func_002F8390__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static destructors: func_002F6B88(0, 0xFFFF).
 *
 * It is listed in the global destructor table.
 *
 * @return nothing useful (func_002F6B88 returns void)
 */
void* func_002F8390(void* self)
{
    return func_002F6B88(0, 0xffff);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cAttachedEmitterFX_fillEmitterTypes0To9);
#ifdef SKIP_ASM
extern tAttachedEmitterTypeData* cAttachedEmitterFX_mEmitterDataArray;

/**
 * Fills attached-emitter types 0 to 9 of the table cAttachedEmitterFX_mEmitterDataArray (tAttachedEmitterTypeData
 * records).
 *
 * cAttachedEmitterFX_loadEmitterTypes allocates the 20-record table (5440 bytes, "AttachedEmitterTypeData") and then calls this and
 * cAttachedEmitterFX_fillEmitterTypes10To19 (types 10 to 19). cAttachedEmitterFX_createEmitter creates attached emitters from it by kind.
 */
extern "C" void cAttachedEmitterFX_fillEmitterTypes0To9(void)
{
    tAttachedEmitterTypeData* emitterTypes = cAttachedEmitterFX_mEmitterDataArray;
    emitterTypes[0].particle.NumParticles = 1;
    emitterTypes[0].particle.NumBlur = 0;
    emitterTypes[0].particle.Duration = -1.0f;
    emitterTypes[0].particle.Damp = 1.0f;
    emitterTypes[0].particle.Size = 40.0f;
    emitterTypes[0].particle.Life = 1.0f;
    emitterTypes[0].particle.SizeR = 0.0f;
    emitterTypes[0].particle.LifeR = 0.0f;
    emitterTypes[0].particle.BlurStep = 0.0f;
    emitterTypes[0].particle.OffX = 0.0f;
    emitterTypes[0].particle.OffY = 0.0f;
    emitterTypes[0].particle.OffZ = 0.0f;
    emitterTypes[0].particle.R0X = 0.0f;
    emitterTypes[0].particle.R0Y = 0.0f;
    emitterTypes[0].particle.R0Z = 0.0f;
    emitterTypes[0].particle.R1X = 0.0f;
    emitterTypes[0].particle.R1Y = 0.0f;
    emitterTypes[0].particle.R1Z = 0.0f;
    emitterTypes[0].particle.VelX = 0.0f;
    emitterTypes[0].particle.VelY = 0.0f;
    emitterTypes[0].particle.VelZ = 0.0f;
    emitterTypes[0].particle.R0VX = 150.0f;
    emitterTypes[0].particle.R0VY = 0.0f;
    emitterTypes[0].particle.R0VZ = 0.0f;
    emitterTypes[0].particle.R1VX = 0.0f;
    emitterTypes[0].particle.R1VY = 150.0f;
    emitterTypes[0].particle.R1VZ = 0.0f;
    emitterTypes[0].particle.R2VX = 0.0f;
    emitterTypes[0].particle.R2VY = 0.0f;
    emitterTypes[0].particle.R2VZ = 150.0f;
    emitterTypes[0].particle.ForceX = 0.0f;
    emitterTypes[0].particle.ForceY = 0.0f;
    emitterTypes[0].particle.ForceZ = 0.0f;
    emitterTypes[0].particle.StartColA = 1.0f;
    emitterTypes[0].particle.StartColR = 1.0f;
    emitterTypes[0].particle.StartColG = 1.0f;
    emitterTypes[0].particle.StartColB = 1.0f;
    emitterTypes[0].particle.EndColA = 1.0f;
    emitterTypes[0].particle.EndColR = 1.0f;
    emitterTypes[0].particle.EndColG = 1.0f;
    emitterTypes[0].particle.EndColB = 1.0f;
    emitterTypes[0].particle.R0A = 0.0f;
    emitterTypes[0].particle.R0R = 0.0f;
    emitterTypes[0].particle.R0G = 0.0f;
    emitterTypes[0].particle.R0B = 0.0f;
    emitterTypes[0].particle.R1A = 0.0f;
    emitterTypes[0].particle.R1R = 0.0f;
    emitterTypes[0].particle.R1G = 0.0f;
    emitterTypes[0].particle.R1B = 0.0f;
    emitterTypes[0].particle.BlendMode = 1;
    emitterTypes[0].particle.SizeFinal = 20.0f;
    emitterTypes[0].particle.TextureId = 5;
    emitterTypes[0].particle.NumFlipTextures = 1;
    emitterTypes[0].particle.FlipTextureRate = 20.0f;
    emitterTypes[0].velScale = 1.0f;
    emitterTypes[0].nrmScale = 0.0f;
    emitterTypes[0].nrmSpeedScale = 0.0f;
    emitterTypes[0].offX = 0.0f;
    emitterTypes[0].offY = 0.0f;
    emitterTypes[0].offZ = 0.0f;
    emitterTypes[0].dirX = 0.0f;
    emitterTypes[0].dirY = 0.0f;
    emitterTypes[0].dirZ = 0.0f;
    emitterTypes[0].minSpeed = 0.0f;
    emitterTypes[0].maxSpeed = 140.0f;
    emitterTypes[0].chance = 1.0f;
    emitterTypes[0].pulse = 1.0f;
    emitterTypes[0].pulseRate = 1.0f;
    emitterTypes[1].particle.NumParticles = 1;
    emitterTypes[1].particle.NumBlur = 0;
    emitterTypes[1].particle.Duration = -1.0f;
    emitterTypes[1].particle.Damp = 1.5f;
    emitterTypes[1].particle.Size = 70.0f;
    emitterTypes[1].particle.Life = 0.25f;
    emitterTypes[1].particle.SizeR = 50.0f;
    emitterTypes[1].particle.LifeR = 0.0f;
    emitterTypes[1].particle.BlurStep = 0.0f;
    emitterTypes[1].particle.OffX = 0.0f;
    emitterTypes[1].particle.OffY = 0.0f;
    emitterTypes[1].particle.OffZ = 0.0f;
    emitterTypes[1].particle.R0X = 10.0f;
    emitterTypes[1].particle.R0Y = 0.0f;
    emitterTypes[1].particle.R0Z = 0.0f;
    emitterTypes[1].particle.R1X = 0.0f;
    emitterTypes[1].particle.R1Y = 10.0f;
    emitterTypes[1].particle.R1Z = 0.0f;
    emitterTypes[1].particle.VelX = 0.0f;
    emitterTypes[1].particle.VelY = 0.0f;
    emitterTypes[1].particle.VelZ = 0.0f;
    emitterTypes[1].particle.R0VX = 100.0f;
    emitterTypes[1].particle.R0VY = 0.0f;
    emitterTypes[1].particle.R0VZ = 0.0f;
    emitterTypes[1].particle.R1VX = 0.0f;
    emitterTypes[1].particle.R1VY = 100.0f;
    emitterTypes[1].particle.R1VZ = 0.0f;
    emitterTypes[1].particle.R2VX = 0.0f;
    emitterTypes[1].particle.R2VY = 0.0f;
    emitterTypes[1].particle.R2VZ = 100.0f;
    emitterTypes[1].particle.ForceX = 0.0f;
    emitterTypes[1].particle.ForceY = 0.0f;
    emitterTypes[1].particle.ForceZ = 1690.0f;
    emitterTypes[1].particle.StartColA = 1.0f;
    emitterTypes[1].particle.StartColR = 1.0f;
    emitterTypes[1].particle.StartColG = 1.0f;
    emitterTypes[1].particle.StartColB = 1.0f;
    emitterTypes[1].particle.EndColA = 0.0f;
    emitterTypes[1].particle.EndColR = 1.0f;
    emitterTypes[1].particle.EndColG = 0.0f;
    emitterTypes[1].particle.EndColB = 0.0f;
    emitterTypes[1].particle.R0A = 0.0f;
    emitterTypes[1].particle.R0R = 0.0f;
    emitterTypes[1].particle.R0G = 0.0f;
    emitterTypes[1].particle.R0B = 0.0f;
    emitterTypes[1].particle.R1A = 0.0f;
    emitterTypes[1].particle.R1R = 0.0f;
    emitterTypes[1].particle.R1G = 0.0f;
    emitterTypes[1].particle.R1B = 0.0f;
    emitterTypes[1].particle.BlendMode = 0;
    emitterTypes[1].particle.SizeFinal = 0.0f;
    emitterTypes[1].particle.TextureId = 24;
    emitterTypes[1].particle.NumFlipTextures = 1;
    emitterTypes[1].particle.FlipTextureRate = 20.0f;
    emitterTypes[1].velScale = 1.0f;
    emitterTypes[1].nrmScale = 0.0f;
    emitterTypes[1].nrmSpeedScale = 0.0f;
    emitterTypes[1].offX = 3.0f;
    emitterTypes[1].offY = 0.0f;
    emitterTypes[1].offZ = 3.0f;
    emitterTypes[1].dirX = 0.0f;
    emitterTypes[1].dirY = 0.0f;
    emitterTypes[1].dirZ = 0.0f;
    emitterTypes[1].minSpeed = 0.0f;
    emitterTypes[1].maxSpeed = 140.0f;
    emitterTypes[1].chance = 1.0f;
    emitterTypes[1].pulse = 1.0f;
    emitterTypes[1].pulseRate = 1.0f;
    emitterTypes[2].particle.NumParticles = 1;
    emitterTypes[2].particle.NumBlur = 0;
    emitterTypes[2].particle.Duration = -1.0f;
    emitterTypes[2].particle.Damp = 1.0f;
    emitterTypes[2].particle.Size = 30.0f;
    emitterTypes[2].particle.Life = 0.16501f;
    emitterTypes[2].particle.SizeR = 0.0f;
    emitterTypes[2].particle.LifeR = 0.0f;
    emitterTypes[2].particle.BlurStep = 0.0f;
    emitterTypes[2].particle.OffX = 0.0f;
    emitterTypes[2].particle.OffY = 0.0f;
    emitterTypes[2].particle.OffZ = 0.0f;
    emitterTypes[2].particle.R0X = 0.0f;
    emitterTypes[2].particle.R0Y = 0.0f;
    emitterTypes[2].particle.R0Z = 0.0f;
    emitterTypes[2].particle.R1X = 0.0f;
    emitterTypes[2].particle.R1Y = 0.0f;
    emitterTypes[2].particle.R1Z = 0.0f;
    emitterTypes[2].particle.VelX = 0.0f;
    emitterTypes[2].particle.VelY = 0.0f;
    emitterTypes[2].particle.VelZ = 0.0f;
    emitterTypes[2].particle.R0VX = 50.0f;
    emitterTypes[2].particle.R0VY = 0.0f;
    emitterTypes[2].particle.R0VZ = 0.0f;
    emitterTypes[2].particle.R1VX = 0.0f;
    emitterTypes[2].particle.R1VY = 100.0f;
    emitterTypes[2].particle.R1VZ = 0.0f;
    emitterTypes[2].particle.R2VX = 0.0f;
    emitterTypes[2].particle.R2VY = 0.0f;
    emitterTypes[2].particle.R2VZ = 100.0f;
    emitterTypes[2].particle.ForceX = 0.0f;
    emitterTypes[2].particle.ForceY = 0.0f;
    emitterTypes[2].particle.ForceZ = 655.0f;
    emitterTypes[2].particle.StartColA = 1.0f;
    emitterTypes[2].particle.StartColR = 1.0f;
    emitterTypes[2].particle.StartColG = 1.0f;
    emitterTypes[2].particle.StartColB = 1.0f;
    emitterTypes[2].particle.EndColA = 0.0f;
    emitterTypes[2].particle.EndColR = 1.0f;
    emitterTypes[2].particle.EndColG = 0.0f;
    emitterTypes[2].particle.EndColB = 0.0f;
    emitterTypes[2].particle.R0A = 0.0f;
    emitterTypes[2].particle.R0R = 0.0f;
    emitterTypes[2].particle.R0G = 0.0f;
    emitterTypes[2].particle.R0B = 0.0f;
    emitterTypes[2].particle.R1A = 0.0f;
    emitterTypes[2].particle.R1R = 0.0f;
    emitterTypes[2].particle.R1G = 0.0f;
    emitterTypes[2].particle.R1B = 0.0f;
    emitterTypes[2].particle.BlendMode = 0;
    emitterTypes[2].particle.SizeFinal = 0.0f;
    emitterTypes[2].particle.TextureId = 24;
    emitterTypes[2].particle.NumFlipTextures = 1;
    emitterTypes[2].particle.FlipTextureRate = 20.0f;
    emitterTypes[2].velScale = 1.0f;
    emitterTypes[2].nrmScale = 0.0f;
    emitterTypes[2].nrmSpeedScale = 0.0f;
    emitterTypes[2].offX = 10.0f;
    emitterTypes[2].offY = 0.0f;
    emitterTypes[2].offZ = 0.0f;
    emitterTypes[2].dirX = 0.0f;
    emitterTypes[2].dirY = 0.0f;
    emitterTypes[2].dirZ = 0.0f;
    emitterTypes[2].minSpeed = 0.0f;
    emitterTypes[2].maxSpeed = 140.0f;
    emitterTypes[2].chance = 1.0f;
    emitterTypes[2].pulse = 1.0f;
    emitterTypes[2].pulseRate = 1.0f;
    emitterTypes[3].particle.NumParticles = 1;
    emitterTypes[3].particle.NumBlur = 0;
    emitterTypes[3].particle.Duration = -1.0f;
    emitterTypes[3].particle.Damp = 1.0f;
    emitterTypes[3].particle.Size = 55.55201f;
    emitterTypes[3].particle.Life = 0.1f;
    emitterTypes[3].particle.SizeR = 0.0f;
    emitterTypes[3].particle.LifeR = 0.0f;
    emitterTypes[3].particle.BlurStep = 0.0f;
    emitterTypes[3].particle.OffX = 0.0f;
    emitterTypes[3].particle.OffY = 0.0f;
    emitterTypes[3].particle.OffZ = 0.0f;
    emitterTypes[3].particle.R0X = 0.0f;
    emitterTypes[3].particle.R0Y = 0.0f;
    emitterTypes[3].particle.R0Z = 0.0f;
    emitterTypes[3].particle.R1X = 0.0f;
    emitterTypes[3].particle.R1Y = 0.0f;
    emitterTypes[3].particle.R1Z = 0.0f;
    emitterTypes[3].particle.VelX = 0.0f;
    emitterTypes[3].particle.VelY = 0.0f;
    emitterTypes[3].particle.VelZ = 0.0f;
    emitterTypes[3].particle.R0VX = 50.0f;
    emitterTypes[3].particle.R0VY = 0.0f;
    emitterTypes[3].particle.R0VZ = 0.0f;
    emitterTypes[3].particle.R1VX = 0.0f;
    emitterTypes[3].particle.R1VY = 500.0f;
    emitterTypes[3].particle.R1VZ = 0.0f;
    emitterTypes[3].particle.R2VX = 0.0f;
    emitterTypes[3].particle.R2VY = 0.0f;
    emitterTypes[3].particle.R2VZ = 500.0f;
    emitterTypes[3].particle.ForceX = 0.0f;
    emitterTypes[3].particle.ForceY = 0.0f;
    emitterTypes[3].particle.ForceZ = -200.0f;
    emitterTypes[3].particle.StartColA = 1.0f;
    emitterTypes[3].particle.StartColR = 1.0f;
    emitterTypes[3].particle.StartColG = 0.2f;
    emitterTypes[3].particle.StartColB = 0.2f;
    emitterTypes[3].particle.EndColA = 0.0f;
    emitterTypes[3].particle.EndColR = 1.0f;
    emitterTypes[3].particle.EndColG = 0.2f;
    emitterTypes[3].particle.EndColB = 0.2f;
    emitterTypes[3].particle.R0A = 0.0f;
    emitterTypes[3].particle.R0R = 0.0f;
    emitterTypes[3].particle.R0G = 0.0f;
    emitterTypes[3].particle.R0B = 0.0f;
    emitterTypes[3].particle.R1A = 0.0f;
    emitterTypes[3].particle.R1R = 0.0f;
    emitterTypes[3].particle.R1G = 0.0f;
    emitterTypes[3].particle.R1B = 0.0f;
    emitterTypes[3].particle.BlendMode = 0;
    emitterTypes[3].particle.SizeFinal = 0.0f;
    emitterTypes[3].particle.TextureId = 24;
    emitterTypes[3].particle.NumFlipTextures = 1;
    emitterTypes[3].particle.FlipTextureRate = 20.0f;
    emitterTypes[3].velScale = 1.0f;
    emitterTypes[3].nrmScale = 0.0f;
    emitterTypes[3].nrmSpeedScale = 0.0f;
    emitterTypes[3].offX = 10.0f;
    emitterTypes[3].offY = 0.0f;
    emitterTypes[3].offZ = 0.0f;
    emitterTypes[3].dirX = 0.0f;
    emitterTypes[3].dirY = 0.0f;
    emitterTypes[3].dirZ = 0.0f;
    emitterTypes[3].minSpeed = 0.0f;
    emitterTypes[3].maxSpeed = 140.0f;
    emitterTypes[3].chance = 1.0f;
    emitterTypes[3].pulse = 1.0f;
    emitterTypes[3].pulseRate = 1.0f;
    emitterTypes[4].particle.NumParticles = 2;
    emitterTypes[4].particle.NumBlur = 0;
    emitterTypes[4].particle.Duration = -1.0f;
    emitterTypes[4].particle.Damp = 1.0f;
    emitterTypes[4].particle.Size = 100.0f;
    emitterTypes[4].particle.Life = 0.4f;
    emitterTypes[4].particle.SizeR = 0.0f;
    emitterTypes[4].particle.LifeR = 0.0f;
    emitterTypes[4].particle.BlurStep = 0.0f;
    emitterTypes[4].particle.OffX = 0.0f;
    emitterTypes[4].particle.OffY = 0.0f;
    emitterTypes[4].particle.OffZ = 0.0f;
    emitterTypes[4].particle.R0X = 0.0f;
    emitterTypes[4].particle.R0Y = 0.0f;
    emitterTypes[4].particle.R0Z = 0.0f;
    emitterTypes[4].particle.R1X = 0.0f;
    emitterTypes[4].particle.R1Y = 0.0f;
    emitterTypes[4].particle.R1Z = 0.0f;
    emitterTypes[4].particle.VelX = 0.0f;
    emitterTypes[4].particle.VelY = 0.0f;
    emitterTypes[4].particle.VelZ = 0.0f;
    emitterTypes[4].particle.R0VX = 100.0f;
    emitterTypes[4].particle.R0VY = 0.0f;
    emitterTypes[4].particle.R0VZ = 0.0f;
    emitterTypes[4].particle.R1VX = 0.0f;
    emitterTypes[4].particle.R1VY = 100.0f;
    emitterTypes[4].particle.R1VZ = 0.0f;
    emitterTypes[4].particle.R2VX = 0.0f;
    emitterTypes[4].particle.R2VY = 0.0f;
    emitterTypes[4].particle.R2VZ = 100.0f;
    emitterTypes[4].particle.ForceX = 0.0f;
    emitterTypes[4].particle.ForceY = 0.0f;
    emitterTypes[4].particle.ForceZ = 500.0f;
    emitterTypes[4].particle.StartColA = 1.0f;
    emitterTypes[4].particle.StartColR = 1.0f;
    emitterTypes[4].particle.StartColG = 1.0f;
    emitterTypes[4].particle.StartColB = 1.0f;
    emitterTypes[4].particle.EndColA = 0.0f;
    emitterTypes[4].particle.EndColR = 1.0f;
    emitterTypes[4].particle.EndColG = 0.0f;
    emitterTypes[4].particle.EndColB = 0.0f;
    emitterTypes[4].particle.R0A = 0.0f;
    emitterTypes[4].particle.R0R = 0.0f;
    emitterTypes[4].particle.R0G = 0.0f;
    emitterTypes[4].particle.R0B = 0.0f;
    emitterTypes[4].particle.R1A = 0.0f;
    emitterTypes[4].particle.R1R = 0.0f;
    emitterTypes[4].particle.R1G = 0.0f;
    emitterTypes[4].particle.R1B = 0.0f;
    emitterTypes[4].particle.BlendMode = 0;
    emitterTypes[4].particle.SizeFinal = 40.0f;
    emitterTypes[4].particle.TextureId = 24;
    emitterTypes[4].particle.NumFlipTextures = 1;
    emitterTypes[4].particle.FlipTextureRate = 20.0f;
    emitterTypes[4].velScale = 1.25f;
    emitterTypes[4].nrmScale = 0.0f;
    emitterTypes[4].nrmSpeedScale = 0.0f;
    emitterTypes[4].offX = 0.0f;
    emitterTypes[4].offY = 8.0f;
    emitterTypes[4].offZ = 0.0f;
    emitterTypes[4].dirX = 0.0f;
    emitterTypes[4].dirY = 0.0f;
    emitterTypes[4].dirZ = 0.0f;
    emitterTypes[4].minSpeed = 0.0f;
    emitterTypes[4].maxSpeed = 140.0f;
    emitterTypes[4].chance = 1.0f;
    emitterTypes[4].pulse = 1.0f;
    emitterTypes[4].pulseRate = 1.0f;
    emitterTypes[5].particle.NumParticles = 1;
    emitterTypes[5].particle.NumBlur = 0;
    emitterTypes[5].particle.Duration = -1.0f;
    emitterTypes[5].particle.Damp = 1.5f;
    emitterTypes[5].particle.Size = 10.0f;
    emitterTypes[5].particle.Life = 0.5f;
    emitterTypes[5].particle.SizeR = 0.0f;
    emitterTypes[5].particle.LifeR = 0.0f;
    emitterTypes[5].particle.BlurStep = 0.0f;
    emitterTypes[5].particle.OffX = 0.0f;
    emitterTypes[5].particle.OffY = 0.0f;
    emitterTypes[5].particle.OffZ = 0.0f;
    emitterTypes[5].particle.R0X = 0.0f;
    emitterTypes[5].particle.R0Y = 0.0f;
    emitterTypes[5].particle.R0Z = 0.0f;
    emitterTypes[5].particle.R1X = 0.0f;
    emitterTypes[5].particle.R1Y = 0.0f;
    emitterTypes[5].particle.R1Z = 0.0f;
    emitterTypes[5].particle.VelX = 0.0f;
    emitterTypes[5].particle.VelY = 0.0f;
    emitterTypes[5].particle.VelZ = 0.0f;
    emitterTypes[5].particle.R0VX = 40.0f;
    emitterTypes[5].particle.R0VY = 0.0f;
    emitterTypes[5].particle.R0VZ = 0.0f;
    emitterTypes[5].particle.R1VX = 0.0f;
    emitterTypes[5].particle.R1VY = 40.0f;
    emitterTypes[5].particle.R1VZ = 0.0f;
    emitterTypes[5].particle.R2VX = 0.0f;
    emitterTypes[5].particle.R2VY = 0.0f;
    emitterTypes[5].particle.R2VZ = 40.0f;
    emitterTypes[5].particle.ForceX = 0.0f;
    emitterTypes[5].particle.ForceY = 0.0f;
    emitterTypes[5].particle.ForceZ = 500.0f;
    emitterTypes[5].particle.StartColA = 0.999f;
    emitterTypes[5].particle.StartColR = 0.3995f;
    emitterTypes[5].particle.StartColG = 0.4f;
    emitterTypes[5].particle.StartColB = 0.4f;
    emitterTypes[5].particle.EndColA = 0.0f;
    emitterTypes[5].particle.EndColR = 0.09875f;
    emitterTypes[5].particle.EndColG = 0.115f;
    emitterTypes[5].particle.EndColB = 0.1075f;
    emitterTypes[5].particle.R0A = 0.0f;
    emitterTypes[5].particle.R0R = 0.0f;
    emitterTypes[5].particle.R0G = 0.0f;
    emitterTypes[5].particle.R0B = 0.0f;
    emitterTypes[5].particle.R1A = 0.0f;
    emitterTypes[5].particle.R1R = 0.0f;
    emitterTypes[5].particle.R1G = 0.0f;
    emitterTypes[5].particle.R1B = 0.0f;
    emitterTypes[5].particle.BlendMode = 1;
    emitterTypes[5].particle.SizeFinal = 120.0f;
    emitterTypes[5].particle.TextureId = 25;
    emitterTypes[5].particle.NumFlipTextures = 1;
    emitterTypes[5].particle.FlipTextureRate = 20.0f;
    emitterTypes[5].velScale = 0.8f;
    emitterTypes[5].nrmScale = 0.0f;
    emitterTypes[5].nrmSpeedScale = 0.0f;
    emitterTypes[5].offX = 0.0f;
    emitterTypes[5].offY = 7.0f;
    emitterTypes[5].offZ = 0.0f;
    emitterTypes[5].dirX = 0.0f;
    emitterTypes[5].dirY = 0.0f;
    emitterTypes[5].dirZ = 0.0f;
    emitterTypes[5].minSpeed = 0.0f;
    emitterTypes[5].maxSpeed = 140.0f;
    emitterTypes[5].chance = 1.0f;
    emitterTypes[5].pulse = 1.0f;
    emitterTypes[5].pulseRate = 1.0f;
    emitterTypes[6].particle.NumParticles = 2;
    emitterTypes[6].particle.NumBlur = 0;
    emitterTypes[6].particle.Duration = -1.0f;
    emitterTypes[6].particle.Damp = 1.0f;
    emitterTypes[6].particle.Size = 24.0f;
    emitterTypes[6].particle.Life = 0.1f;
    emitterTypes[6].particle.SizeR = 6.0f;
    emitterTypes[6].particle.LifeR = 0.1f;
    emitterTypes[6].particle.BlurStep = 0.09f;
    emitterTypes[6].particle.OffX = 0.0f;
    emitterTypes[6].particle.OffY = 0.0f;
    emitterTypes[6].particle.OffZ = 0.0f;
    emitterTypes[6].particle.R0X = 0.0f;
    emitterTypes[6].particle.R0Y = 0.0f;
    emitterTypes[6].particle.R0Z = 0.0f;
    emitterTypes[6].particle.R1X = 0.0f;
    emitterTypes[6].particle.R1Y = 0.0f;
    emitterTypes[6].particle.R1Z = 0.0f;
    emitterTypes[6].particle.VelX = 0.0f;
    emitterTypes[6].particle.VelY = 0.0f;
    emitterTypes[6].particle.VelZ = 0.0f;
    emitterTypes[6].particle.R0VX = 0.0f;
    emitterTypes[6].particle.R0VY = 0.0f;
    emitterTypes[6].particle.R0VZ = 0.0f;
    emitterTypes[6].particle.R1VX = 0.0f;
    emitterTypes[6].particle.R1VY = 0.0f;
    emitterTypes[6].particle.R1VZ = 0.0f;
    emitterTypes[6].particle.R2VX = 0.0f;
    emitterTypes[6].particle.R2VY = 0.0f;
    emitterTypes[6].particle.R2VZ = 0.0f;
    emitterTypes[6].particle.ForceX = 0.0f;
    emitterTypes[6].particle.ForceY = 0.0f;
    emitterTypes[6].particle.ForceZ = 0.0f;
    emitterTypes[6].particle.StartColA = 1.0f;
    emitterTypes[6].particle.StartColR = 0.045f;
    emitterTypes[6].particle.StartColG = 0.00875f;
    emitterTypes[6].particle.StartColB = 1.0f;
    emitterTypes[6].particle.EndColA = 0.0f;
    emitterTypes[6].particle.EndColR = 1.0f;
    emitterTypes[6].particle.EndColG = 0.96675f;
    emitterTypes[6].particle.EndColB = 1.0f;
    emitterTypes[6].particle.R0A = 0.5f;
    emitterTypes[6].particle.R0R = 0.0f;
    emitterTypes[6].particle.R0G = 0.0f;
    emitterTypes[6].particle.R0B = 0.0f;
    emitterTypes[6].particle.R1A = 0.0f;
    emitterTypes[6].particle.R1R = 0.0f;
    emitterTypes[6].particle.R1G = 0.0f;
    emitterTypes[6].particle.R1B = 0.0f;
    emitterTypes[6].particle.BlendMode = 0;
    emitterTypes[6].particle.SizeFinal = 0.0f;
    emitterTypes[6].particle.TextureId = 5;
    emitterTypes[6].particle.NumFlipTextures = 1;
    emitterTypes[6].particle.FlipTextureRate = 20.0f;
    emitterTypes[6].velScale = 1.2f;
    emitterTypes[6].nrmScale = 0.0f;
    emitterTypes[6].nrmSpeedScale = 0.0f;
    emitterTypes[6].offX = -21.5f;
    emitterTypes[6].offY = -13.75f;
    emitterTypes[6].offZ = -21.5f;
    emitterTypes[6].dirX = -372.75f;
    emitterTypes[6].dirY = 0.0f;
    emitterTypes[6].dirZ = -3.0f;
    emitterTypes[6].minSpeed = 0.0f;
    emitterTypes[6].maxSpeed = 140.0f;
    emitterTypes[6].chance = 1.0f;
    emitterTypes[6].pulse = 1.0f;
    emitterTypes[6].pulseRate = 0.0f;
    emitterTypes[7].particle.NumParticles = 2;
    emitterTypes[7].particle.NumBlur = 0;
    emitterTypes[7].particle.Duration = -1.0f;
    emitterTypes[7].particle.Damp = 1.0f;
    emitterTypes[7].particle.Size = 24.0f;
    emitterTypes[7].particle.Life = 0.1f;
    emitterTypes[7].particle.SizeR = 6.0f;
    emitterTypes[7].particle.LifeR = 0.1f;
    emitterTypes[7].particle.BlurStep = 0.09f;
    emitterTypes[7].particle.OffX = 0.0f;
    emitterTypes[7].particle.OffY = 0.0f;
    emitterTypes[7].particle.OffZ = 0.0f;
    emitterTypes[7].particle.R0X = 0.0f;
    emitterTypes[7].particle.R0Y = 0.0f;
    emitterTypes[7].particle.R0Z = 0.0f;
    emitterTypes[7].particle.R1X = 0.0f;
    emitterTypes[7].particle.R1Y = 0.0f;
    emitterTypes[7].particle.R1Z = 0.0f;
    emitterTypes[7].particle.VelX = 0.0f;
    emitterTypes[7].particle.VelY = 0.0f;
    emitterTypes[7].particle.VelZ = 0.0f;
    emitterTypes[7].particle.R0VX = 0.0f;
    emitterTypes[7].particle.R0VY = 0.0f;
    emitterTypes[7].particle.R0VZ = 0.0f;
    emitterTypes[7].particle.R1VX = 0.0f;
    emitterTypes[7].particle.R1VY = 0.0f;
    emitterTypes[7].particle.R1VZ = 0.0f;
    emitterTypes[7].particle.R2VX = 0.0f;
    emitterTypes[7].particle.R2VY = 0.0f;
    emitterTypes[7].particle.R2VZ = 0.0f;
    emitterTypes[7].particle.ForceX = 0.0f;
    emitterTypes[7].particle.ForceY = 0.0f;
    emitterTypes[7].particle.ForceZ = 0.0f;
    emitterTypes[7].particle.StartColA = 1.0f;
    emitterTypes[7].particle.StartColR = 0.045f;
    emitterTypes[7].particle.StartColG = 0.00875f;
    emitterTypes[7].particle.StartColB = 1.0f;
    emitterTypes[7].particle.EndColA = 0.0f;
    emitterTypes[7].particle.EndColR = 1.0f;
    emitterTypes[7].particle.EndColG = 0.96675f;
    emitterTypes[7].particle.EndColB = 1.0f;
    emitterTypes[7].particle.R0A = 0.5f;
    emitterTypes[7].particle.R0R = 0.0f;
    emitterTypes[7].particle.R0G = 0.0f;
    emitterTypes[7].particle.R0B = 0.0f;
    emitterTypes[7].particle.R1A = 0.0f;
    emitterTypes[7].particle.R1R = 0.0f;
    emitterTypes[7].particle.R1G = 0.0f;
    emitterTypes[7].particle.R1B = 0.0f;
    emitterTypes[7].particle.BlendMode = 0;
    emitterTypes[7].particle.SizeFinal = 0.0f;
    emitterTypes[7].particle.TextureId = 5;
    emitterTypes[7].particle.NumFlipTextures = 1;
    emitterTypes[7].particle.FlipTextureRate = 20.0f;
    emitterTypes[7].velScale = 1.2f;
    emitterTypes[7].nrmScale = 0.0f;
    emitterTypes[7].nrmSpeedScale = 0.0f;
    emitterTypes[7].offX = -21.5f;
    emitterTypes[7].offY = 16.25f;
    emitterTypes[7].offZ = -21.5f;
    emitterTypes[7].dirX = -372.75f;
    emitterTypes[7].dirY = 0.0f;
    emitterTypes[7].dirZ = -3.0f;
    emitterTypes[7].minSpeed = 0.0f;
    emitterTypes[7].maxSpeed = 140.0f;
    emitterTypes[7].chance = 1.0f;
    emitterTypes[7].pulse = 1.0f;
    emitterTypes[7].pulseRate = 54.5f;
    emitterTypes[8].particle.NumParticles = 3;
    emitterTypes[8].particle.NumBlur = 0;
    emitterTypes[8].particle.Duration = -1.0f;
    emitterTypes[8].particle.Damp = 1.0f;
    emitterTypes[8].particle.Size = 6.97601f;
    emitterTypes[8].particle.Life = 0.1f;
    emitterTypes[8].particle.SizeR = 6.208f;
    emitterTypes[8].particle.LifeR = 0.1f;
    emitterTypes[8].particle.BlurStep = 0.01f;
    emitterTypes[8].particle.OffX = 0.0f;
    emitterTypes[8].particle.OffY = 0.0f;
    emitterTypes[8].particle.OffZ = 0.0f;
    emitterTypes[8].particle.R0X = 6.0f;
    emitterTypes[8].particle.R0Y = 0.0f;
    emitterTypes[8].particle.R0Z = 0.0f;
    emitterTypes[8].particle.R1X = 0.0f;
    emitterTypes[8].particle.R1Y = 6.0f;
    emitterTypes[8].particle.R1Z = 0.0f;
    emitterTypes[8].particle.VelX = 0.0f;
    emitterTypes[8].particle.VelY = 0.0f;
    emitterTypes[8].particle.VelZ = 0.0f;
    emitterTypes[8].particle.R0VX = 0.0f;
    emitterTypes[8].particle.R0VY = 0.0f;
    emitterTypes[8].particle.R0VZ = 0.0f;
    emitterTypes[8].particle.R1VX = 87.5f;
    emitterTypes[8].particle.R1VY = 0.0f;
    emitterTypes[8].particle.R1VZ = 0.0f;
    emitterTypes[8].particle.R2VX = 0.0f;
    emitterTypes[8].particle.R2VY = 270.0f;
    emitterTypes[8].particle.R2VZ = 0.0f;
    emitterTypes[8].particle.ForceX = 0.0f;
    emitterTypes[8].particle.ForceY = 0.0f;
    emitterTypes[8].particle.ForceZ = 0.0f;
    emitterTypes[8].particle.StartColA = 0.92425f;
    emitterTypes[8].particle.StartColR = 1.0f;
    emitterTypes[8].particle.StartColG = 1.0f;
    emitterTypes[8].particle.StartColB = 0.42425f;
    emitterTypes[8].particle.EndColA = 0.0f;
    emitterTypes[8].particle.EndColR = 0.93575f;
    emitterTypes[8].particle.EndColG = 0.0f;
    emitterTypes[8].particle.EndColB = 0.0f;
    emitterTypes[8].particle.R0A = 0.0f;
    emitterTypes[8].particle.R0R = 0.115f;
    emitterTypes[8].particle.R0G = 0.0f;
    emitterTypes[8].particle.R0B = 0.0f;
    emitterTypes[8].particle.R1A = 0.0f;
    emitterTypes[8].particle.R1R = 0.0f;
    emitterTypes[8].particle.R1G = 0.0f;
    emitterTypes[8].particle.R1B = 0.0f;
    emitterTypes[8].particle.BlendMode = 0;
    emitterTypes[8].particle.SizeFinal = 20.6f;
    emitterTypes[8].particle.TextureId = 5;
    emitterTypes[8].particle.NumFlipTextures = 1;
    emitterTypes[8].particle.FlipTextureRate = 20.0f;
    emitterTypes[8].velScale = 1.2f;
    emitterTypes[8].nrmScale = 0.0f;
    emitterTypes[8].nrmSpeedScale = 0.0f;
    emitterTypes[8].offX = -39.5f;
    emitterTypes[8].offY = 0.0f;
    emitterTypes[8].offZ = -21.5f;
    emitterTypes[8].dirX = -394.25f;
    emitterTypes[8].dirY = 0.0f;
    emitterTypes[8].dirZ = 0.0f;
    emitterTypes[8].minSpeed = 0.0f;
    emitterTypes[8].maxSpeed = 110.0f;
    emitterTypes[8].chance = 1.0f;
    emitterTypes[8].pulse = 1.0f;
    emitterTypes[8].pulseRate = 1.0f;
    emitterTypes[9].particle.NumParticles = 8;
    emitterTypes[9].particle.NumBlur = 0;
    emitterTypes[9].particle.Duration = -1.0f;
    emitterTypes[9].particle.Damp = 1.0f;
    emitterTypes[9].particle.Size = 6.97601f;
    emitterTypes[9].particle.Life = 0.2f;
    emitterTypes[9].particle.SizeR = 6.208f;
    emitterTypes[9].particle.LifeR = 0.2f;
    emitterTypes[9].particle.BlurStep = 0.01f;
    emitterTypes[9].particle.OffX = 0.0f;
    emitterTypes[9].particle.OffY = 0.0f;
    emitterTypes[9].particle.OffZ = 0.0f;
    emitterTypes[9].particle.R0X = 6.0f;
    emitterTypes[9].particle.R0Y = 0.0f;
    emitterTypes[9].particle.R0Z = 0.0f;
    emitterTypes[9].particle.R1X = 0.0f;
    emitterTypes[9].particle.R1Y = 6.0f;
    emitterTypes[9].particle.R1Z = 0.0f;
    emitterTypes[9].particle.VelX = 0.0f;
    emitterTypes[9].particle.VelY = 0.0f;
    emitterTypes[9].particle.VelZ = 0.0f;
    emitterTypes[9].particle.R0VX = 0.0f;
    emitterTypes[9].particle.R0VY = 0.0f;
    emitterTypes[9].particle.R0VZ = 0.0f;
    emitterTypes[9].particle.R1VX = 87.5f;
    emitterTypes[9].particle.R1VY = 0.0f;
    emitterTypes[9].particle.R1VZ = 0.0f;
    emitterTypes[9].particle.R2VX = 0.0f;
    emitterTypes[9].particle.R2VY = 270.0f;
    emitterTypes[9].particle.R2VZ = 0.0f;
    emitterTypes[9].particle.ForceX = 0.0f;
    emitterTypes[9].particle.ForceY = 0.0f;
    emitterTypes[9].particle.ForceZ = 0.0f;
    emitterTypes[9].particle.StartColA = 0.92425f;
    emitterTypes[9].particle.StartColR = 1.0f;
    emitterTypes[9].particle.StartColG = 1.0f;
    emitterTypes[9].particle.StartColB = 0.42425f;
    emitterTypes[9].particle.EndColA = 0.0f;
    emitterTypes[9].particle.EndColR = 0.93575f;
    emitterTypes[9].particle.EndColG = 0.0f;
    emitterTypes[9].particle.EndColB = 0.0f;
    emitterTypes[9].particle.R0A = 0.0f;
    emitterTypes[9].particle.R0R = 0.115f;
    emitterTypes[9].particle.R0G = 0.0f;
    emitterTypes[9].particle.R0B = 0.0f;
    emitterTypes[9].particle.R1A = 0.0f;
    emitterTypes[9].particle.R1R = 0.0f;
    emitterTypes[9].particle.R1G = 0.0f;
    emitterTypes[9].particle.R1B = 0.0f;
    emitterTypes[9].particle.BlendMode = 0;
    emitterTypes[9].particle.SizeFinal = 20.6f;
    emitterTypes[9].particle.TextureId = 5;
    emitterTypes[9].particle.NumFlipTextures = 1;
    emitterTypes[9].particle.FlipTextureRate = 20.0f;
    emitterTypes[9].velScale = 1.2f;
    emitterTypes[9].nrmScale = 0.0f;
    emitterTypes[9].nrmSpeedScale = 0.0f;
    emitterTypes[9].offX = -39.5f;
    emitterTypes[9].offY = 0.0f;
    emitterTypes[9].offZ = -21.5f;
    emitterTypes[9].dirX = -394.25f;
    emitterTypes[9].dirY = 0.0f;
    emitterTypes[9].dirZ = 0.0f;
    emitterTypes[9].minSpeed = 110.0f;
    emitterTypes[9].maxSpeed = 140.0f;
    emitterTypes[9].chance = 1.0f;
    emitterTypes[9].pulse = 1.0f;
    emitterTypes[9].pulseRate = 1.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", func_002F8FF8__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * cAttachedEmitterFX_freeEmitterTypes calls it, with func_002FA5F8__FPv, before freeing the attached-emitter type table cAttachedEmitterFX_mEmitterDataArray.
 */
void func_002F8FF8(void* self)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", func_002F9000);
#ifdef SKIP_ASM
/**
 * Returns @p self unchanged.
 *
 * The definition is variadic, so it first spills the argument registers. Nothing in the retail code references it.
 *
 * @return @p self
 */
extern "C" void* func_002F9000(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", func_002F9040);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
inline void* operator new(unsigned int, void* p) { return p; }

struct sColor_2F9040 {
    float r, g, b, a;
    sColor_2F9040(float ar, float ag, float ab, float aa) : r(ar), g(ag), b(ab), a(aa) {}
};

extern sColor_2F9040 cfm_sav_Render_Halo_SUN_kSunColour_22;
extern sColor_2F9040 cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_22;
extern sColor_2F9040 cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_22;
extern sColor_2F9040 cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_22;
extern sColor_2F9040 cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_22;
extern sColor_2F9040 cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_22;
extern sColor_2F9040 D_004FACF0;
extern sColor_2F9040 D_004FAD00;
extern sColor_2F9040 D_004FAD10;
extern sColor_2F9040 D_004FAD20;
extern sColor_2F9040 D_004FAD30;
extern sColor_2F9040 D_004FAD40;
extern sColor_2F9040 D_004FAD50;
extern sColor_2F9040 D_004FAD60;
extern sColor_2F9040 D_004FAD70;
extern sColor_2F9040 D_004FAD80;
extern sColor_2F9040 D_004FAD90;
extern sColor_2F9040 D_004FADA0;
extern sColor_2F9040 D_004FADB0;
extern sColor_2F9040 D_004FADC0;
extern sColor_2F9040 D_004FADD0;
extern sColor_2F9040 D_004FADE0;
extern sColor_2F9040 D_004FADF0;
extern sColor_2F9040 D_004FAE00;
extern sColor_2F9040 D_004FAE10;
extern sColor_2F9040 D_004FAE20;
extern sColor_2F9040 D_004FAE30;
extern sColor_2F9040 D_004FAE40;
extern sColor_2F9040 D_004FAE50;
extern sColor_2F9040 D_004FAE60;
extern sColor_2F9040 D_004FAE70;
extern sColor_2F9040 D_004FAE80;
extern sColor_2F9040 D_004FAE90;
extern sColor_2F9040 D_004FAEA0;
extern sColor_2F9040 D_004FAEB0;
extern sColor_2F9040 D_004FAEC0;
extern sColor_2F9040 D_004FAED0;
extern sColor_2F9040 D_004FAEE0;
extern sColor_2F9040 D_004FAEF0;
extern sColor_2F9040 D_004FAF00;
extern sColor_2F9040 D_004FAF10;
extern sColor_2F9040 D_004FAF20;
extern sColor_2F9040 D_004FAF30;
extern sColor_2F9040 D_004FAF40;
extern sColor_2F9040 D_004FAF50;
extern sColor_2F9040 D_004FAF60;
extern sColor_2F9040 D_004FAF70;
extern sColor_2F9040 D_004FAF80;
extern sColor_2F9040 D_004FAF90;
extern sColor_2F9040 D_004FAFA0;
extern sColor_2F9040 D_004FAFB0;
extern sColor_2F9040 D_004FAFC0;
extern sColor_2F9040 D_004FAFD0;
extern sColor_2F9040 D_004FAFE0;
extern sColor_2F9040 D_004FAFF0;
extern sColor_2F9040 D_004FB000;

// The unit declares func_002F9040 later as returning void*; bind this body by asm label.
extern "C" void func_002F9040_impl(int initialize, int priority) __asm__("func_002F9040");

/**
 * Runs the static constructors of a second copy of the visual-effects colour presets (cfm_sav_Render_Halo_SUN_kSunColour_22..D_004FB000).
 *
 * Acts only for @p priority DEFAULT_INIT_PRIORITY with @p initialize set: builds the 56 (a, r, g, b) colours, the same
 * presets func_002F6B88 writes to cfm_sav_Render_Halo_SUN_kSunColour_21 onward. func_002F9818__FPv calls it.
 *
 * @param initialize  nonzero to construct; 0 does nothing
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void func_002F9040_impl(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        new (&cfm_sav_Render_Halo_SUN_kSunColour_22) sColor_2F9040(1.0f, 1.0f, 1.0f, 0.5f);
        new (&cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_22) sColor_2F9040(0.4998680055141449f, 1.0f, 1.0f, 0.0f);
        new (&cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_22) sColor_2F9040(0.12951700389385223f, 1.0f, 1.0f, 0.0f);
        new (&cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_22) sColor_2F9040(0.22426900267601013f, 0.9402310252189636f, 0.5425059795379639f, 0.0004030000127386302f);
        new (&cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_22) sColor_2F9040(0.4652079939842224f, 0.32170501351356506f, 0.9943439960479736f, 0.0f);
        new (&cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_22) sColor_2F9040(0.17792600393295288f, 1.0f, 1.0f, 0.0f);
        new (&D_004FACF0) sColor_2F9040(0.4411740005016327f, 0.41388601064682007f, 0.3211260139942169f, 0.4398239850997925f);
        new (&D_004FAD00) sColor_2F9040(0.500997006893158f, 0.24849599599838257f, 1.0f, 1.0f);
        new (&D_004FAD10) sColor_2F9040(0.27687299251556396f, 0.6395620107650757f, 0.13423900306224823f, 0.0f);
        new (&D_004FAD20) sColor_2F9040(0.8936439752578735f, 0.5263469815254211f, 0.5051450133323669f, 0.8687300086021423f);
        new (&D_004FAD30) sColor_2F9040(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FAD40) sColor_2F9040(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_004FAD50) sColor_2F9040(1.0f, 0.550000011920929f, 0.5350000262260437f, 0.550000011920929f);
        new (&D_004FAD60) sColor_2F9040(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FAD70) sColor_2F9040(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FAD80) sColor_2F9040(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_004FAD90) sColor_2F9040(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_004FADA0) sColor_2F9040(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FADB0) sColor_2F9040(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_004FADC0) sColor_2F9040(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_004FADD0) sColor_2F9040(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_004FADE0) sColor_2F9040(1.0f, 0.7828119993209839f, 0.06171900033950806f, 0.03984399884939194f);
        new (&D_004FADF0) sColor_2F9040(1.0f, 1.0f, 0.7988259792327881f, 0.0f);
        new (&D_004FAE00) sColor_2F9040(0.9886710047721863f, 0.9230499863624573f, 0.34311699867248535f, 0.0f);
        new (&D_004FAE10) sColor_2F9040(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FAE20) sColor_2F9040(1.0f, 1.0f, 0.7976430058479309f, 0.0f);
        new (&D_004FAE30) sColor_2F9040(1.0f, 0.9222670197486877f, 0.34179699420928955f, 0.0f);
        new (&D_004FAE40) sColor_2F9040(1.0f, 0.7847639918327332f, 0.06054700165987015f, 0.04062499850988388f);
        new (&D_004FAE50) sColor_2F9040(1.0f, 0.800000011920929f, 0.44999998807907104f, 1.0f);
        new (&D_004FAE60) sColor_2F9040(1.0f, 0.3281260132789612f, 1.0f, 0.3539060056209564f);
        new (&D_004FAE70) sColor_2F9040(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FAE80) sColor_2F9040(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FAE90) sColor_2F9040(1.0f, 0.8613290190696716f, 0.38124799728393555f, 0.0f);
        new (&D_004FAEA0) sColor_2F9040(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FAEB0) sColor_2F9040(1.0f, 0.3244380056858063f, 1.0f, 0.0f);
        new (&D_004FAEC0) sColor_2F9040(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FAED0) sColor_2F9040(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004FAEE0) sColor_2F9040(0.7007060050964355f, 0.0f, 0.0f, 0.0f);
        new (&D_004FAEF0) sColor_2F9040(1.0f, 0.7828530073165894f, 0.06140600144863129f, 0.04146299883723259f);
        new (&D_004FAF00) sColor_2F9040(1.0f, 0.32487601041793823f, 1.0f, 0.35280099511146545f);
        new (&D_004FAF10) sColor_2F9040(1.0f, 1.0f, 0.7977359890937805f, 0.0f);
        new (&D_004FAF20) sColor_2F9040(1.0f, 0.4937489926815033f, 1.0f, 0.49179700016975403f);
        new (&D_004FAF30) sColor_2F9040(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FAF40) sColor_2F9040(1.0f, 0.800000011920929f, 1.0f, 0.800000011920929f);
        new (&D_004FAF50) sColor_2F9040(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004FAF60) sColor_2F9040(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004FAF70) sColor_2F9040(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004FAF80) sColor_2F9040(1.0f, 0.3273420035839081f, 1.0f, 0.35390499234199524f);
        new (&D_004FAF90) sColor_2F9040(1.0f, 1.0f, 0.061000000685453415f, 0.039000000804662704f);
        new (&D_004FAFA0) sColor_2F9040(1.0f, 1.0f, 0.7999979853630066f, 0.0f);
        new (&D_004FAFB0) sColor_2F9040(1.0f, 0.9589840173721313f, 0.6143789887428284f, 0.0f);
        new (&D_004FAFC0) sColor_2F9040(1.0f, 0.9285150170326233f, 0.3399839997291565f, 0.0f);
        new (&D_004FAFD0) sColor_2F9040(1.0f, 0.8738250136375427f, 0.24931700527668f, 0.017578000202775f);
        new (&D_004FAFE0) sColor_2F9040(1.0f, 0.7843739986419678f, 0.06132800132036209f, 0.03945299983024597f);
        new (&D_004FAFF0) sColor_2F9040(1.0f, 0.0f, 1.0f, 0.0f);
        new (&D_004FB000) sColor_2F9040(1.0f, 1.0f, 0.0f, 0.0f);
    }
}
#endif

extern "C" void* func_002F9040(int, int);

//99.38%
INCLUDE_ASM("visualfx/worldlightman", func_002F9818__FPv);
#ifdef SKIP_ASM
/**
 * Runs func_002F9040(1, 0xFFFF): a global constructor listed in the constructor table.
 *
 * @return nothing useful (func_002F9040 returns void)
 */
void* func_002F9818(void* self)
{
    return func_002F9040(1, 0xffff);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", cAttachedEmitterFX_fillEmitterTypes10To19);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern tAttachedEmitterTypeData* cAttachedEmitterFX_mEmitterDataArray;

/**
 * Fills attached-emitter types 10 to 19 of the table cAttachedEmitterFX_mEmitterDataArray (tAttachedEmitterTypeData
 * records).
 *
 * cAttachedEmitterFX_loadEmitterTypes calls it right after cAttachedEmitterFX_fillEmitterTypes0To9 (types 0 to 9).
 */
extern "C" void cAttachedEmitterFX_fillEmitterTypes10To19(void)
{
    tAttachedEmitterTypeData* emitterTypes = cAttachedEmitterFX_mEmitterDataArray;
    emitterTypes[10].particle.NumParticles = 5;
    emitterTypes[10].particle.NumBlur = 0;
    emitterTypes[10].particle.Duration = -1.0f;
    emitterTypes[10].particle.Damp = 0.8f;
    emitterTypes[10].particle.Size = 5.0f;
    emitterTypes[10].particle.Life = 0.25f;
    emitterTypes[10].particle.SizeR = 0.0f;
    emitterTypes[10].particle.LifeR = 0.1f;
    emitterTypes[10].particle.BlurStep = 0.0f;
    emitterTypes[10].particle.OffX = 0.0f;
    emitterTypes[10].particle.OffY = 0.0f;
    emitterTypes[10].particle.OffZ = 0.0f;
    emitterTypes[10].particle.R0X = 0.0f;
    emitterTypes[10].particle.R0Y = 0.0f;
    emitterTypes[10].particle.R0Z = 0.0f;
    emitterTypes[10].particle.R1X = 0.0f;
    emitterTypes[10].particle.R1Y = 0.0f;
    emitterTypes[10].particle.R1Z = 0.0f;
    emitterTypes[10].particle.VelX = 0.0f;
    emitterTypes[10].particle.VelY = 0.0f;
    emitterTypes[10].particle.VelZ = 0.0f;
    emitterTypes[10].particle.R0VX = 400.0f;
    emitterTypes[10].particle.R0VY = 0.0f;
    emitterTypes[10].particle.R0VZ = 0.0f;
    emitterTypes[10].particle.R1VX = 0.0f;
    emitterTypes[10].particle.R1VY = 400.0f;
    emitterTypes[10].particle.R1VZ = 0.0f;
    emitterTypes[10].particle.R2VX = 0.0f;
    emitterTypes[10].particle.R2VY = 0.0f;
    emitterTypes[10].particle.R2VZ = 400.0f;
    emitterTypes[10].particle.ForceX = 0.0f;
    emitterTypes[10].particle.ForceY = 0.0f;
    emitterTypes[10].particle.ForceZ = -185.0f;
    emitterTypes[10].particle.StartColA = 1.0f;
    emitterTypes[10].particle.StartColR = 1.0f;
    emitterTypes[10].particle.StartColG = 0.391f;
    emitterTypes[10].particle.StartColB = 0.059f;
    emitterTypes[10].particle.EndColA = 0.0f;
    emitterTypes[10].particle.EndColR = 1.0f;
    emitterTypes[10].particle.EndColG = 0.97275f;
    emitterTypes[10].particle.EndColB = 0.0f;
    emitterTypes[10].particle.R0A = 0.0f;
    emitterTypes[10].particle.R0R = 0.0f;
    emitterTypes[10].particle.R0G = 0.0f;
    emitterTypes[10].particle.R0B = 0.0f;
    emitterTypes[10].particle.R1A = 0.0f;
    emitterTypes[10].particle.R1R = 0.3515f;
    emitterTypes[10].particle.R1G = 0.0f;
    emitterTypes[10].particle.R1B = 0.0f;
    emitterTypes[10].particle.BlendMode = 0;
    emitterTypes[10].particle.SizeFinal = 0.0f;
    emitterTypes[10].particle.TextureId = 41;
    emitterTypes[10].particle.NumFlipTextures = 1;
    emitterTypes[10].particle.FlipTextureRate = 20.0f;
    emitterTypes[10].velScale = 1.2f;
    emitterTypes[10].nrmScale = 0.0f;
    emitterTypes[10].nrmSpeedScale = 0.0f;
    emitterTypes[10].offX = 16.25f;
    emitterTypes[10].offY = 3.0f;
    emitterTypes[10].offZ = 18.0f;
    emitterTypes[10].dirX = 0.0f;
    emitterTypes[10].dirY = 0.0f;
    emitterTypes[10].dirZ = 0.0f;
    emitterTypes[10].minSpeed = 0.0f;
    emitterTypes[10].maxSpeed = 140.0f;
    emitterTypes[10].chance = 1.0f;
    emitterTypes[10].pulse = 0.45f;
    emitterTypes[10].pulseRate = 0.7f;
    emitterTypes[11].particle.NumParticles = 10;
    emitterTypes[11].particle.NumBlur = 0;
    emitterTypes[11].particle.Duration = -1.0f;
    emitterTypes[11].particle.Damp = 1.0f;
    emitterTypes[11].particle.Size = 4.0f;
    emitterTypes[11].particle.Life = 1.2f;
    emitterTypes[11].particle.SizeR = 5.0f;
    emitterTypes[11].particle.LifeR = 2.0f;
    emitterTypes[11].particle.BlurStep = 0.0f;
    emitterTypes[11].particle.OffX = 0.0f;
    emitterTypes[11].particle.OffY = 0.0f;
    emitterTypes[11].particle.OffZ = 0.0f;
    emitterTypes[11].particle.R0X = 17.75f;
    emitterTypes[11].particle.R0Y = 0.0f;
    emitterTypes[11].particle.R0Z = 0.0f;
    emitterTypes[11].particle.R1X = 0.0f;
    emitterTypes[11].particle.R1Y = 17.75f;
    emitterTypes[11].particle.R1Z = 0.0f;
    emitterTypes[11].particle.VelX = 0.0f;
    emitterTypes[11].particle.VelY = 0.0f;
    emitterTypes[11].particle.VelZ = 0.0f;
    emitterTypes[11].particle.R0VX = 75.0f;
    emitterTypes[11].particle.R0VY = 0.0f;
    emitterTypes[11].particle.R0VZ = 0.0f;
    emitterTypes[11].particle.R1VX = 0.0f;
    emitterTypes[11].particle.R1VY = 75.0f;
    emitterTypes[11].particle.R1VZ = 0.0f;
    emitterTypes[11].particle.R2VX = 0.0f;
    emitterTypes[11].particle.R2VY = 0.0f;
    emitterTypes[11].particle.R2VZ = 120.0f;
    emitterTypes[11].particle.ForceX = 0.0f;
    emitterTypes[11].particle.ForceY = 0.0f;
    emitterTypes[11].particle.ForceZ = 10.0f;
    emitterTypes[11].particle.StartColA = 0.56375f;
    emitterTypes[11].particle.StartColR = 0.76525f;
    emitterTypes[11].particle.StartColG = 0.75725f;
    emitterTypes[11].particle.StartColB = 0.7755f;
    emitterTypes[11].particle.EndColA = 0.0f;
    emitterTypes[11].particle.EndColR = 1.0f;
    emitterTypes[11].particle.EndColG = 1.0f;
    emitterTypes[11].particle.EndColB = 1.0f;
    emitterTypes[11].particle.R0A = 0.0f;
    emitterTypes[11].particle.R0R = 0.02975f;
    emitterTypes[11].particle.R0G = 0.02975f;
    emitterTypes[11].particle.R0B = 0.0f;
    emitterTypes[11].particle.R1A = 0.0f;
    emitterTypes[11].particle.R1R = 0.4395f;
    emitterTypes[11].particle.R1G = 0.43625f;
    emitterTypes[11].particle.R1B = 0.4485f;
    emitterTypes[11].particle.BlendMode = 1;
    emitterTypes[11].particle.SizeFinal = 70.0f;
    emitterTypes[11].particle.TextureId = 5;
    emitterTypes[11].particle.NumFlipTextures = 1;
    emitterTypes[11].particle.FlipTextureRate = 20.0f;
    emitterTypes[11].velScale = 1.1f;
    emitterTypes[11].nrmScale = 0.0f;
    emitterTypes[11].nrmSpeedScale = 0.0f;
    emitterTypes[11].offX = 75.0f;
    emitterTypes[11].offY = 0.0f;
    emitterTypes[11].offZ = -60.0f;
    emitterTypes[11].dirX = 172.5f;
    emitterTypes[11].dirY = 0.0f;
    emitterTypes[11].dirZ = -223.0f;
    emitterTypes[11].minSpeed = 0.0f;
    emitterTypes[11].maxSpeed = 55.0f;
    emitterTypes[11].chance = 1.0f;
    emitterTypes[11].pulse = 0.42f;
    emitterTypes[11].pulseRate = 0.2f;
    emitterTypes[12].particle.NumParticles = 8;
    emitterTypes[12].particle.NumBlur = 4;
    emitterTypes[12].particle.Duration = -1.0f;
    emitterTypes[12].particle.Damp = 1.0f;
    emitterTypes[12].particle.Size = 1e-05f;
    emitterTypes[12].particle.Life = 0.01f;
    emitterTypes[12].particle.SizeR = 10.112f;
    emitterTypes[12].particle.LifeR = 0.0f;
    emitterTypes[12].particle.BlurStep = 0.001f;
    emitterTypes[12].particle.OffX = 0.0f;
    emitterTypes[12].particle.OffY = 0.0f;
    emitterTypes[12].particle.OffZ = 0.0f;
    emitterTypes[12].particle.R0X = 0.0f;
    emitterTypes[12].particle.R0Y = 0.0f;
    emitterTypes[12].particle.R0Z = 0.0f;
    emitterTypes[12].particle.R1X = 0.0f;
    emitterTypes[12].particle.R1Y = 0.0f;
    emitterTypes[12].particle.R1Z = 0.0f;
    emitterTypes[12].particle.VelX = 0.0f;
    emitterTypes[12].particle.VelY = 0.0f;
    emitterTypes[12].particle.VelZ = 0.0f;
    emitterTypes[12].particle.R0VX = 0.0f;
    emitterTypes[12].particle.R0VY = 0.0f;
    emitterTypes[12].particle.R0VZ = 0.0f;
    emitterTypes[12].particle.R1VX = 0.0f;
    emitterTypes[12].particle.R1VY = 0.0f;
    emitterTypes[12].particle.R1VZ = 0.0f;
    emitterTypes[12].particle.R2VX = 0.0f;
    emitterTypes[12].particle.R2VY = 0.0f;
    emitterTypes[12].particle.R2VZ = 0.0f;
    emitterTypes[12].particle.ForceX = 0.0f;
    emitterTypes[12].particle.ForceY = 0.0f;
    emitterTypes[12].particle.ForceZ = 0.0f;
    emitterTypes[12].particle.StartColA = 1.0f;
    emitterTypes[12].particle.StartColR = 1.0f;
    emitterTypes[12].particle.StartColG = 0.37575f;
    emitterTypes[12].particle.StartColB = 0.21975f;
    emitterTypes[12].particle.EndColA = 0.0f;
    emitterTypes[12].particle.EndColR = 1.0f;
    emitterTypes[12].particle.EndColG = 0.97275f;
    emitterTypes[12].particle.EndColB = 0.0f;
    emitterTypes[12].particle.R0A = 0.0f;
    emitterTypes[12].particle.R0R = 0.045f;
    emitterTypes[12].particle.R0G = 0.045f;
    emitterTypes[12].particle.R0B = 0.0485f;
    emitterTypes[12].particle.R1A = 0.0f;
    emitterTypes[12].particle.R1R = 0.2725f;
    emitterTypes[12].particle.R1G = 0.0f;
    emitterTypes[12].particle.R1B = 0.0f;
    emitterTypes[12].particle.BlendMode = 0;
    emitterTypes[12].particle.SizeFinal = 0.0f;
    emitterTypes[12].particle.TextureId = 41;
    emitterTypes[12].particle.NumFlipTextures = 1;
    emitterTypes[12].particle.FlipTextureRate = 20.0f;
    emitterTypes[12].velScale = 1.2f;
    emitterTypes[12].nrmScale = 0.0f;
    emitterTypes[12].nrmSpeedScale = 0.0f;
    emitterTypes[12].offX = 16.25f;
    emitterTypes[12].offY = 3.0f;
    emitterTypes[12].offZ = 18.0f;
    emitterTypes[12].dirX = 0.0f;
    emitterTypes[12].dirY = 0.0f;
    emitterTypes[12].dirZ = 0.0f;
    emitterTypes[12].minSpeed = 0.0f;
    emitterTypes[12].maxSpeed = 140.0f;
    emitterTypes[12].chance = 1.0f;
    emitterTypes[12].pulse = 1.0f;
    emitterTypes[12].pulseRate = 1.0f;
    emitterTypes[13].particle.NumParticles = 15;
    emitterTypes[13].particle.NumBlur = 0;
    emitterTypes[13].particle.Duration = -1.0f;
    emitterTypes[13].particle.Damp = 1.0f;
    emitterTypes[13].particle.Size = 2.0f;
    emitterTypes[13].particle.Life = 1.2f;
    emitterTypes[13].particle.SizeR = 2.5f;
    emitterTypes[13].particle.LifeR = 2.0f;
    emitterTypes[13].particle.BlurStep = 0.0f;
    emitterTypes[13].particle.OffX = 0.0f;
    emitterTypes[13].particle.OffY = 0.0f;
    emitterTypes[13].particle.OffZ = 0.0f;
    emitterTypes[13].particle.R0X = 17.75f;
    emitterTypes[13].particle.R0Y = 0.0f;
    emitterTypes[13].particle.R0Z = 0.0f;
    emitterTypes[13].particle.R1X = 0.0f;
    emitterTypes[13].particle.R1Y = 17.75f;
    emitterTypes[13].particle.R1Z = 0.0f;
    emitterTypes[13].particle.VelX = 0.0f;
    emitterTypes[13].particle.VelY = 0.0f;
    emitterTypes[13].particle.VelZ = 0.0f;
    emitterTypes[13].particle.R0VX = 87.5f;
    emitterTypes[13].particle.R0VY = 0.0f;
    emitterTypes[13].particle.R0VZ = 0.0f;
    emitterTypes[13].particle.R1VX = 0.0f;
    emitterTypes[13].particle.R1VY = 152.5f;
    emitterTypes[13].particle.R1VZ = 0.0f;
    emitterTypes[13].particle.R2VX = 0.0f;
    emitterTypes[13].particle.R2VY = 0.0f;
    emitterTypes[13].particle.R2VZ = 100.0f;
    emitterTypes[13].particle.ForceX = 0.0f;
    emitterTypes[13].particle.ForceY = 0.0f;
    emitterTypes[13].particle.ForceZ = 10.0f;
    emitterTypes[13].particle.StartColA = 0.5755f;
    emitterTypes[13].particle.StartColR = 0.66125f;
    emitterTypes[13].particle.StartColG = 0.6485f;
    emitterTypes[13].particle.StartColB = 0.66825f;
    emitterTypes[13].particle.EndColA = 0.0f;
    emitterTypes[13].particle.EndColR = 0.2725f;
    emitterTypes[13].particle.EndColG = 0.2725f;
    emitterTypes[13].particle.EndColB = 0.28475f;
    emitterTypes[13].particle.R0A = 0.0f;
    emitterTypes[13].particle.R0R = 0.02975f;
    emitterTypes[13].particle.R0G = 0.02975f;
    emitterTypes[13].particle.R0B = 0.0f;
    emitterTypes[13].particle.R1A = 0.0f;
    emitterTypes[13].particle.R1R = 0.24525f;
    emitterTypes[13].particle.R1G = 0.24525f;
    emitterTypes[13].particle.R1B = 0.26675f;
    emitterTypes[13].particle.BlendMode = 1;
    emitterTypes[13].particle.SizeFinal = 200.0f;
    emitterTypes[13].particle.TextureId = 5;
    emitterTypes[13].particle.NumFlipTextures = 1;
    emitterTypes[13].particle.FlipTextureRate = 20.0f;
    emitterTypes[13].velScale = 1.2f;
    emitterTypes[13].nrmScale = 0.0f;
    emitterTypes[13].nrmSpeedScale = 0.0f;
    emitterTypes[13].offX = 75.0f;
    emitterTypes[13].offY = 0.0f;
    emitterTypes[13].offZ = -60.0f;
    emitterTypes[13].dirX = 172.5f;
    emitterTypes[13].dirY = 0.0f;
    emitterTypes[13].dirZ = -223.0f;
    emitterTypes[13].minSpeed = 55.0f;
    emitterTypes[13].maxSpeed = 105.0f;
    emitterTypes[13].chance = 1.0f;
    emitterTypes[13].pulse = 0.5f;
    emitterTypes[13].pulseRate = 0.3f;
    emitterTypes[14].particle.NumParticles = 10;
    emitterTypes[14].particle.NumBlur = 0;
    emitterTypes[14].particle.Duration = -1.0f;
    emitterTypes[14].particle.Damp = 1.0f;
    emitterTypes[14].particle.Size = 3.52001f;
    emitterTypes[14].particle.Life = 1.2f;
    emitterTypes[14].particle.SizeR = 2.24f;
    emitterTypes[14].particle.LifeR = 2.3f;
    emitterTypes[14].particle.BlurStep = 0.0f;
    emitterTypes[14].particle.OffX = 0.0f;
    emitterTypes[14].particle.OffY = 0.0f;
    emitterTypes[14].particle.OffZ = 0.0f;
    emitterTypes[14].particle.R0X = 17.75f;
    emitterTypes[14].particle.R0Y = 0.0f;
    emitterTypes[14].particle.R0Z = 0.0f;
    emitterTypes[14].particle.R1X = 0.0f;
    emitterTypes[14].particle.R1Y = 17.75f;
    emitterTypes[14].particle.R1Z = 0.0f;
    emitterTypes[14].particle.VelX = 0.0f;
    emitterTypes[14].particle.VelY = 0.0f;
    emitterTypes[14].particle.VelZ = 0.0f;
    emitterTypes[14].particle.R0VX = 87.5f;
    emitterTypes[14].particle.R0VY = 0.0f;
    emitterTypes[14].particle.R0VZ = 0.0f;
    emitterTypes[14].particle.R1VX = 0.0f;
    emitterTypes[14].particle.R1VY = 152.5f;
    emitterTypes[14].particle.R1VZ = 0.0f;
    emitterTypes[14].particle.R2VX = 0.0f;
    emitterTypes[14].particle.R2VY = 0.0f;
    emitterTypes[14].particle.R2VZ = 270.0f;
    emitterTypes[14].particle.ForceX = 0.0f;
    emitterTypes[14].particle.ForceY = 0.0f;
    emitterTypes[14].particle.ForceZ = 10.0f;
    emitterTypes[14].particle.StartColA = 0.33f;
    emitterTypes[14].particle.StartColR = 0.36125f;
    emitterTypes[14].particle.StartColG = 0.3485f;
    emitterTypes[14].particle.StartColB = 0.391f;
    emitterTypes[14].particle.EndColA = 0.0f;
    emitterTypes[14].particle.EndColR = 0.0f;
    emitterTypes[14].particle.EndColG = 0.0f;
    emitterTypes[14].particle.EndColB = 0.0f;
    emitterTypes[14].particle.R0A = 0.0f;
    emitterTypes[14].particle.R0R = 0.1295f;
    emitterTypes[14].particle.R0G = 0.1295f;
    emitterTypes[14].particle.R0B = 0.0f;
    emitterTypes[14].particle.R1A = 0.0f;
    emitterTypes[14].particle.R1R = 0.44525f;
    emitterTypes[14].particle.R1G = 0.44525f;
    emitterTypes[14].particle.R1B = 0.4665f;
    emitterTypes[14].particle.BlendMode = 1;
    emitterTypes[14].particle.SizeFinal = 300.0f;
    emitterTypes[14].particle.TextureId = 5;
    emitterTypes[14].particle.NumFlipTextures = 1;
    emitterTypes[14].particle.FlipTextureRate = 20.0f;
    emitterTypes[14].velScale = 1.1f;
    emitterTypes[14].nrmScale = 0.0f;
    emitterTypes[14].nrmSpeedScale = 0.0f;
    emitterTypes[14].offX = 75.0f;
    emitterTypes[14].offY = 0.0f;
    emitterTypes[14].offZ = -60.0f;
    emitterTypes[14].dirX = 200.0f;
    emitterTypes[14].dirY = 0.0f;
    emitterTypes[14].dirZ = -273.0f;
    emitterTypes[14].minSpeed = 105.0f;
    emitterTypes[14].maxSpeed = 140.0f;
    emitterTypes[14].chance = 1.0f;
    emitterTypes[14].pulse = 1.0f;
    emitterTypes[14].pulseRate = 0.4f;
    emitterTypes[15].particle.NumParticles = 1;
    emitterTypes[15].particle.NumBlur = 0;
    emitterTypes[15].particle.Duration = -1.0f;
    emitterTypes[15].particle.Damp = 1.0f;
    emitterTypes[15].particle.Size = 4.0f;
    emitterTypes[15].particle.Life = 1.0f;
    emitterTypes[15].particle.SizeR = 0.0f;
    emitterTypes[15].particle.LifeR = 0.0f;
    emitterTypes[15].particle.BlurStep = 0.0f;
    emitterTypes[15].particle.OffX = 0.0f;
    emitterTypes[15].particle.OffY = 0.0f;
    emitterTypes[15].particle.OffZ = 0.0f;
    emitterTypes[15].particle.R0X = 0.0f;
    emitterTypes[15].particle.R0Y = 0.0f;
    emitterTypes[15].particle.R0Z = 0.0f;
    emitterTypes[15].particle.R1X = 0.0f;
    emitterTypes[15].particle.R1Y = 0.0f;
    emitterTypes[15].particle.R1Z = 0.0f;
    emitterTypes[15].particle.VelX = 0.0f;
    emitterTypes[15].particle.VelY = 0.0f;
    emitterTypes[15].particle.VelZ = 0.0f;
    emitterTypes[15].particle.R0VX = 0.0f;
    emitterTypes[15].particle.R0VY = 0.0f;
    emitterTypes[15].particle.R0VZ = 0.0f;
    emitterTypes[15].particle.R1VX = 0.0f;
    emitterTypes[15].particle.R1VY = 0.0f;
    emitterTypes[15].particle.R1VZ = 0.0f;
    emitterTypes[15].particle.R2VX = 0.0f;
    emitterTypes[15].particle.R2VY = 0.0f;
    emitterTypes[15].particle.R2VZ = 0.0f;
    emitterTypes[15].particle.ForceX = 0.0f;
    emitterTypes[15].particle.ForceY = 0.0f;
    emitterTypes[15].particle.ForceZ = 0.0f;
    emitterTypes[15].particle.StartColA = 1.0f;
    emitterTypes[15].particle.StartColR = 1.0f;
    emitterTypes[15].particle.StartColG = 1.0f;
    emitterTypes[15].particle.StartColB = 1.0f;
    emitterTypes[15].particle.EndColA = 1.0f;
    emitterTypes[15].particle.EndColR = 1.0f;
    emitterTypes[15].particle.EndColG = 1.0f;
    emitterTypes[15].particle.EndColB = 1.0f;
    emitterTypes[15].particle.R0A = 0.0f;
    emitterTypes[15].particle.R0R = 0.0f;
    emitterTypes[15].particle.R0G = 0.0f;
    emitterTypes[15].particle.R0B = 0.0f;
    emitterTypes[15].particle.R1A = 0.0f;
    emitterTypes[15].particle.R1R = 0.0f;
    emitterTypes[15].particle.R1G = 0.0f;
    emitterTypes[15].particle.R1B = 0.0f;
    emitterTypes[15].particle.BlendMode = 1;
    emitterTypes[15].particle.SizeFinal = 0.0f;
    emitterTypes[15].particle.TextureId = 5;
    emitterTypes[15].particle.NumFlipTextures = 1;
    emitterTypes[15].particle.FlipTextureRate = 20.0f;
    emitterTypes[15].velScale = 0.0f;
    emitterTypes[15].nrmScale = 0.0f;
    emitterTypes[15].nrmSpeedScale = 0.0f;
    emitterTypes[15].offX = 0.0f;
    emitterTypes[15].offY = 0.0f;
    emitterTypes[15].offZ = 0.0f;
    emitterTypes[15].dirX = 0.0f;
    emitterTypes[15].dirY = 0.0f;
    emitterTypes[15].dirZ = 0.0f;
    emitterTypes[15].minSpeed = 0.0f;
    emitterTypes[15].maxSpeed = 140.0f;
    emitterTypes[15].chance = 1.0f;
    emitterTypes[15].pulse = 1.0f;
    emitterTypes[15].pulseRate = 1.0f;
    emitterTypes[16].particle.NumParticles = 3;
    emitterTypes[16].particle.NumBlur = 0;
    emitterTypes[16].particle.Duration = -1.0f;
    emitterTypes[16].particle.Damp = 1.0f;
    emitterTypes[16].particle.Size = 9.21601f;
    emitterTypes[16].particle.Life = 0.09001f;
    emitterTypes[16].particle.SizeR = 12.416f;
    emitterTypes[16].particle.LifeR = 0.07625f;
    emitterTypes[16].particle.BlurStep = 0.0f;
    emitterTypes[16].particle.OffX = 0.0f;
    emitterTypes[16].particle.OffY = 0.0f;
    emitterTypes[16].particle.OffZ = 0.0f;
    emitterTypes[16].particle.R0X = 0.1f;
    emitterTypes[16].particle.R0Y = 0.0f;
    emitterTypes[16].particle.R0Z = 0.0f;
    emitterTypes[16].particle.R1X = 0.0f;
    emitterTypes[16].particle.R1Y = 0.1f;
    emitterTypes[16].particle.R1Z = 0.0f;
    emitterTypes[16].particle.VelX = 0.0f;
    emitterTypes[16].particle.VelY = 0.0f;
    emitterTypes[16].particle.VelZ = 0.0f;
    emitterTypes[16].particle.R0VX = 20.0f;
    emitterTypes[16].particle.R0VY = 0.0f;
    emitterTypes[16].particle.R0VZ = 0.0f;
    emitterTypes[16].particle.R1VX = 0.0f;
    emitterTypes[16].particle.R1VY = 20.0f;
    emitterTypes[16].particle.R1VZ = 0.0f;
    emitterTypes[16].particle.R2VX = 0.0f;
    emitterTypes[16].particle.R2VY = 0.0f;
    emitterTypes[16].particle.R2VZ = 20.0f;
    emitterTypes[16].particle.ForceX = 0.0f;
    emitterTypes[16].particle.ForceY = 0.0f;
    emitterTypes[16].particle.ForceZ = 0.0f;
    emitterTypes[16].particle.StartColA = 0.45425f;
    emitterTypes[16].particle.StartColR = 0.0f;
    emitterTypes[16].particle.StartColG = 0.0f;
    emitterTypes[16].particle.StartColB = 1.0f;
    emitterTypes[16].particle.EndColA = 0.0f;
    emitterTypes[16].particle.EndColR = 1.0f;
    emitterTypes[16].particle.EndColG = 0.62725f;
    emitterTypes[16].particle.EndColB = 0.98175f;
    emitterTypes[16].particle.R0A = 0.0f;
    emitterTypes[16].particle.R0R = 0.0f;
    emitterTypes[16].particle.R0G = 0.0f;
    emitterTypes[16].particle.R0B = 0.0f;
    emitterTypes[16].particle.R1A = 0.0f;
    emitterTypes[16].particle.R1R = 0.0f;
    emitterTypes[16].particle.R1G = 0.0f;
    emitterTypes[16].particle.R1B = 0.0f;
    emitterTypes[16].particle.BlendMode = 0;
    emitterTypes[16].particle.SizeFinal = 0.0f;
    emitterTypes[16].particle.TextureId = 5;
    emitterTypes[16].particle.NumFlipTextures = 1;
    emitterTypes[16].particle.FlipTextureRate = 20.0f;
    emitterTypes[16].velScale = 1.2f;
    emitterTypes[16].nrmScale = 0.0f;
    emitterTypes[16].nrmSpeedScale = 0.0f;
    emitterTypes[16].offX = 9.0f;
    emitterTypes[16].offY = 6.25f;
    emitterTypes[16].offZ = 9.0f;
    emitterTypes[16].dirX = 0.0f;
    emitterTypes[16].dirY = 0.0f;
    emitterTypes[16].dirZ = 0.0f;
    emitterTypes[16].minSpeed = 0.0f;
    emitterTypes[16].maxSpeed = 140.0f;
    emitterTypes[16].chance = 1.0f;
    emitterTypes[16].pulse = 0.45f;
    emitterTypes[16].pulseRate = 0.24f;
    emitterTypes[17].particle.NumParticles = 8;
    emitterTypes[17].particle.NumBlur = 0;
    emitterTypes[17].particle.Duration = -1.0f;
    emitterTypes[17].particle.Damp = 1.0f;
    emitterTypes[17].particle.Size = 19.39201f;
    emitterTypes[17].particle.Life = 0.1f;
    emitterTypes[17].particle.SizeR = 36.416f;
    emitterTypes[17].particle.LifeR = 0.09f;
    emitterTypes[17].particle.BlurStep = 0.0f;
    emitterTypes[17].particle.OffX = 0.0f;
    emitterTypes[17].particle.OffY = 0.0f;
    emitterTypes[17].particle.OffZ = 0.0f;
    emitterTypes[17].particle.R0X = 3.0f;
    emitterTypes[17].particle.R0Y = 0.0f;
    emitterTypes[17].particle.R0Z = 0.0f;
    emitterTypes[17].particle.R1X = 0.0f;
    emitterTypes[17].particle.R1Y = 3.0f;
    emitterTypes[17].particle.R1Z = 0.0f;
    emitterTypes[17].particle.VelX = 0.0f;
    emitterTypes[17].particle.VelY = 0.0f;
    emitterTypes[17].particle.VelZ = 0.0f;
    emitterTypes[17].particle.R0VX = 100.0f;
    emitterTypes[17].particle.R0VY = 0.0f;
    emitterTypes[17].particle.R0VZ = 0.0f;
    emitterTypes[17].particle.R1VX = 0.0f;
    emitterTypes[17].particle.R1VY = 100.0f;
    emitterTypes[17].particle.R1VZ = 0.0f;
    emitterTypes[17].particle.R2VX = 0.0f;
    emitterTypes[17].particle.R2VY = 0.0f;
    emitterTypes[17].particle.R2VZ = 100.0f;
    emitterTypes[17].particle.ForceX = 0.0f;
    emitterTypes[17].particle.ForceY = 0.0f;
    emitterTypes[17].particle.ForceZ = 0.0f;
    emitterTypes[17].particle.StartColA = 0.4605f;
    emitterTypes[17].particle.StartColR = 0.0f;
    emitterTypes[17].particle.StartColG = 0.0f;
    emitterTypes[17].particle.StartColB = 0.0f;
    emitterTypes[17].particle.EndColA = 0.0f;
    emitterTypes[17].particle.EndColR = 1.0f;
    emitterTypes[17].particle.EndColG = 1.0f;
    emitterTypes[17].particle.EndColB = 1.0f;
    emitterTypes[17].particle.R0A = 0.0f;
    emitterTypes[17].particle.R0R = 1.0f;
    emitterTypes[17].particle.R0G = 0.0f;
    emitterTypes[17].particle.R0B = 0.0f;
    emitterTypes[17].particle.R1A = 0.0f;
    emitterTypes[17].particle.R1R = 0.0f;
    emitterTypes[17].particle.R1G = 1.0f;
    emitterTypes[17].particle.R1B = 0.0f;
    emitterTypes[17].particle.BlendMode = 0;
    emitterTypes[17].particle.SizeFinal = 1.75f;
    emitterTypes[17].particle.TextureId = 38;
    emitterTypes[17].particle.NumFlipTextures = 1;
    emitterTypes[17].particle.FlipTextureRate = 20.0f;
    emitterTypes[17].velScale = 1.2f;
    emitterTypes[17].nrmScale = 0.0f;
    emitterTypes[17].nrmSpeedScale = 0.0f;
    emitterTypes[17].offX = 36.0f;
    emitterTypes[17].offY = -15.25f;
    emitterTypes[17].offZ = -12.0f;
    emitterTypes[17].dirX = 0.0f;
    emitterTypes[17].dirY = 0.0f;
    emitterTypes[17].dirZ = 0.0f;
    emitterTypes[17].minSpeed = 0.0f;
    emitterTypes[17].maxSpeed = 140.0f;
    emitterTypes[17].chance = 1.0f;
    emitterTypes[17].pulse = 0.7425f;
    emitterTypes[17].pulseRate = 4.25f;
    emitterTypes[18].particle.NumParticles = 3;
    emitterTypes[18].particle.NumBlur = 0;
    emitterTypes[18].particle.Duration = -1.0f;
    emitterTypes[18].particle.Damp = 1.0f;
    emitterTypes[18].particle.Size = 16.25601f;
    emitterTypes[18].particle.Life = 0.27251f;
    emitterTypes[18].particle.SizeR = 11.968f;
    emitterTypes[18].particle.LifeR = 0.13625f;
    emitterTypes[18].particle.BlurStep = 0.0f;
    emitterTypes[18].particle.OffX = 0.0f;
    emitterTypes[18].particle.OffY = 0.0f;
    emitterTypes[18].particle.OffZ = 0.0f;
    emitterTypes[18].particle.R0X = 0.0f;
    emitterTypes[18].particle.R0Y = 0.0f;
    emitterTypes[18].particle.R0Z = 10.0f;
    emitterTypes[18].particle.R1X = 10.0f;
    emitterTypes[18].particle.R1Y = 10.0f;
    emitterTypes[18].particle.R1Z = 0.0f;
    emitterTypes[18].particle.VelX = 0.0f;
    emitterTypes[18].particle.VelY = 0.0f;
    emitterTypes[18].particle.VelZ = 0.0f;
    emitterTypes[18].particle.R0VX = 177.5f;
    emitterTypes[18].particle.R0VY = 0.0f;
    emitterTypes[18].particle.R0VZ = 0.0f;
    emitterTypes[18].particle.R1VX = 0.0f;
    emitterTypes[18].particle.R1VY = 242.5f;
    emitterTypes[18].particle.R1VZ = 0.0f;
    emitterTypes[18].particle.R2VX = 0.0f;
    emitterTypes[18].particle.R2VY = 0.0f;
    emitterTypes[18].particle.R2VZ = 242.5f;
    emitterTypes[18].particle.ForceX = 0.0f;
    emitterTypes[18].particle.ForceY = 0.0f;
    emitterTypes[18].particle.ForceZ = -240.0f;
    emitterTypes[18].particle.StartColA = 1.0f;
    emitterTypes[18].particle.StartColR = 0.90275f;
    emitterTypes[18].particle.StartColG = 0.545f;
    emitterTypes[18].particle.StartColB = 0.0f;
    emitterTypes[18].particle.EndColA = 0.0f;
    emitterTypes[18].particle.EndColR = 0.16975f;
    emitterTypes[18].particle.EndColG = 0.00875f;
    emitterTypes[18].particle.EndColB = 0.0f;
    emitterTypes[18].particle.R0A = 0.0f;
    emitterTypes[18].particle.R0R = 0.0f;
    emitterTypes[18].particle.R0G = 0.0f;
    emitterTypes[18].particle.R0B = 0.1665f;
    emitterTypes[18].particle.R1A = 0.0f;
    emitterTypes[18].particle.R1R = 0.2425f;
    emitterTypes[18].particle.R1G = 0.0f;
    emitterTypes[18].particle.R1B = 0.0f;
    emitterTypes[18].particle.BlendMode = 0;
    emitterTypes[18].particle.SizeFinal = 2.4f;
    emitterTypes[18].particle.TextureId = 41;
    emitterTypes[18].particle.NumFlipTextures = 1;
    emitterTypes[18].particle.FlipTextureRate = 20.0f;
    emitterTypes[18].velScale = 1.5f;
    emitterTypes[18].nrmScale = 0.0f;
    emitterTypes[18].nrmSpeedScale = 0.0f;
    emitterTypes[18].offX = 15.25f;
    emitterTypes[18].offY = -9.25f;
    emitterTypes[18].offZ = 0.0f;
    emitterTypes[18].dirX = 0.0f;
    emitterTypes[18].dirY = 0.0f;
    emitterTypes[18].dirZ = 0.0f;
    emitterTypes[18].minSpeed = 0.0f;
    emitterTypes[18].maxSpeed = 140.0f;
    emitterTypes[18].chance = 1.0f;
    emitterTypes[18].pulse = 1.0f;
    emitterTypes[18].pulseRate = 1.0f;
    emitterTypes[19].particle.NumParticles = 3;
    emitterTypes[19].particle.NumBlur = 0;
    emitterTypes[19].particle.Duration = -1.0f;
    emitterTypes[19].particle.Damp = 1.0f;
    emitterTypes[19].particle.Size = 9.21601f;
    emitterTypes[19].particle.Life = 0.09001f;
    emitterTypes[19].particle.SizeR = 12.416f;
    emitterTypes[19].particle.LifeR = 0.07625f;
    emitterTypes[19].particle.BlurStep = 0.0f;
    emitterTypes[19].particle.OffX = 0.0f;
    emitterTypes[19].particle.OffY = 0.0f;
    emitterTypes[19].particle.OffZ = 0.0f;
    emitterTypes[19].particle.R0X = 0.1f;
    emitterTypes[19].particle.R0Y = 0.0f;
    emitterTypes[19].particle.R0Z = 0.0f;
    emitterTypes[19].particle.R1X = 0.0f;
    emitterTypes[19].particle.R1Y = 0.1f;
    emitterTypes[19].particle.R1Z = 0.0f;
    emitterTypes[19].particle.VelX = 0.0f;
    emitterTypes[19].particle.VelY = 0.0f;
    emitterTypes[19].particle.VelZ = 0.0f;
    emitterTypes[19].particle.R0VX = 20.0f;
    emitterTypes[19].particle.R0VY = 0.0f;
    emitterTypes[19].particle.R0VZ = 0.0f;
    emitterTypes[19].particle.R1VX = 0.0f;
    emitterTypes[19].particle.R1VY = 20.0f;
    emitterTypes[19].particle.R1VZ = 0.0f;
    emitterTypes[19].particle.R2VX = 0.0f;
    emitterTypes[19].particle.R2VY = 0.0f;
    emitterTypes[19].particle.R2VZ = 20.0f;
    emitterTypes[19].particle.ForceX = 0.0f;
    emitterTypes[19].particle.ForceY = 0.0f;
    emitterTypes[19].particle.ForceZ = 0.0f;
    emitterTypes[19].particle.StartColA = 0.45425f;
    emitterTypes[19].particle.StartColR = 0.0f;
    emitterTypes[19].particle.StartColG = 0.0f;
    emitterTypes[19].particle.StartColB = 1.0f;
    emitterTypes[19].particle.EndColA = 0.0f;
    emitterTypes[19].particle.EndColR = 1.0f;
    emitterTypes[19].particle.EndColG = 0.62725f;
    emitterTypes[19].particle.EndColB = 0.98175f;
    emitterTypes[19].particle.R0A = 0.0f;
    emitterTypes[19].particle.R0R = 0.0f;
    emitterTypes[19].particle.R0G = 0.0f;
    emitterTypes[19].particle.R0B = 0.0f;
    emitterTypes[19].particle.R1A = 0.0f;
    emitterTypes[19].particle.R1R = 0.0f;
    emitterTypes[19].particle.R1G = 0.0f;
    emitterTypes[19].particle.R1B = 0.0f;
    emitterTypes[19].particle.BlendMode = 0;
    emitterTypes[19].particle.SizeFinal = 0.0f;
    emitterTypes[19].particle.TextureId = 5;
    emitterTypes[19].particle.NumFlipTextures = 1;
    emitterTypes[19].particle.FlipTextureRate = 20.0f;
    emitterTypes[19].velScale = 1.2f;
    emitterTypes[19].nrmScale = 0.0f;
    emitterTypes[19].nrmSpeedScale = 0.0f;
    emitterTypes[19].offX = 9.0f;
    emitterTypes[19].offY = -6.25f;
    emitterTypes[19].offZ = 9.0f;
    emitterTypes[19].dirX = 0.0f;
    emitterTypes[19].dirY = 0.0f;
    emitterTypes[19].dirZ = 0.0f;
    emitterTypes[19].minSpeed = 0.0f;
    emitterTypes[19].maxSpeed = 140.0f;
    emitterTypes[19].chance = 1.0f;
    emitterTypes[19].pulse = 0.47275f;
    emitterTypes[19].pulseRate = 0.2f;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", func_002FA5F8__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * cAttachedEmitterFX_freeEmitterTypes calls it after func_002F8FF8__FPv, before freeing the attached-emitter type table cAttachedEmitterFX_mEmitterDataArray.
 */
void func_002FA5F8(void* self)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", func_002FA600);
#ifdef SKIP_ASM
/**
 * Returns @p self unchanged.
 *
 * The definition is variadic, so it first spills the argument registers. Nothing in the retail code references it.
 *
 * @return @p self
 */
extern "C" void* func_002FA600(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", func_002FA640);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
struct sColor_2FA640 {
    float r, g, b, a;
    sColor_2FA640(float ar, float ag, float ab, float aa) : r(ar), g(ag), b(ab), a(aa) {}
};

extern sColor_2FA640 cfm_sav_Render_Halo_SUN_kSunColour_23;
extern sColor_2FA640 cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_23;
extern sColor_2FA640 cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_23;
extern sColor_2FA640 cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_23;
extern sColor_2FA640 cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_23;
extern sColor_2FA640 cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_23;
extern sColor_2FA640 D_004FB070;
extern sColor_2FA640 D_004FB080;
extern sColor_2FA640 D_004FB090;
extern sColor_2FA640 D_004FB0A0;
extern sColor_2FA640 D_004FB0B0;
extern sColor_2FA640 D_004FB0C0;
extern sColor_2FA640 D_004FB0D0;
extern sColor_2FA640 D_004FB0E0;
extern sColor_2FA640 D_004FB0F0;
extern sColor_2FA640 D_004FB100;
extern sColor_2FA640 D_004FB110;
extern sColor_2FA640 D_004FB120;
extern sColor_2FA640 D_004FB130;
extern sColor_2FA640 D_004FB140;
extern sColor_2FA640 D_004FB150;
extern sColor_2FA640 D_004FB160;
extern sColor_2FA640 D_004FB170;
extern sColor_2FA640 D_004FB180;
extern sColor_2FA640 D_004FB190;
extern sColor_2FA640 D_004FB1A0;
extern sColor_2FA640 D_004FB1B0;
extern sColor_2FA640 D_004FB1C0;
extern sColor_2FA640 D_004FB1D0;
extern sColor_2FA640 D_004FB1E0;
extern sColor_2FA640 D_004FB1F0;
extern sColor_2FA640 D_004FB200;
extern sColor_2FA640 D_004FB210;
extern sColor_2FA640 D_004FB220;
extern sColor_2FA640 D_004FB230;
extern sColor_2FA640 D_004FB240;
extern sColor_2FA640 D_004FB250;
extern sColor_2FA640 D_004FB260;
extern sColor_2FA640 D_004FB270;
extern sColor_2FA640 D_004FB280;
extern sColor_2FA640 D_004FB290;
extern sColor_2FA640 D_004FB2A0;
extern sColor_2FA640 D_004FB2B0;
extern sColor_2FA640 D_004FB2C0;
extern sColor_2FA640 D_004FB2D0;
extern sColor_2FA640 D_004FB2E0;
extern sColor_2FA640 D_004FB2F0;
extern sColor_2FA640 D_004FB300;
extern sColor_2FA640 D_004FB310;
extern sColor_2FA640 D_004FB320;
extern sColor_2FA640 D_004FB330;
extern sColor_2FA640 D_004FB340;
extern sColor_2FA640 D_004FB350;
extern sColor_2FA640 D_004FB360;
extern sColor_2FA640 D_004FB370;
extern sColor_2FA640 D_004FB380;

// The unit declares func_002FA640 later as returning void*; bind this body by asm label.
extern "C" void func_002FA640_impl(int initialize, int priority) __asm__("func_002FA640");

/**
 * Runs the static constructors of a third copy of the visual-effects colour presets (56 colours from cfm_sav_Render_Halo_SUN_kSunColour_23).
 *
 * Acts only for @p priority DEFAULT_INIT_PRIORITY with @p initialize set; the same presets as func_002F9040.
 * func_002FAE18__FPv calls it.
 *
 * @param initialize  nonzero to construct; 0 does nothing
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void func_002FA640_impl(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        new (&cfm_sav_Render_Halo_SUN_kSunColour_23) sColor_2FA640(1.0f, 1.0f, 1.0f, 0.5f);
        new (&cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_23) sColor_2FA640(0.4998680055141449f, 1.0f, 1.0f, 0.0f);
        new (&cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_23) sColor_2FA640(0.12951700389385223f, 1.0f, 1.0f, 0.0f);
        new (&cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_23) sColor_2FA640(0.22426900267601013f, 0.9402310252189636f, 0.5425059795379639f, 0.0004030000127386302f);
        new (&cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_23) sColor_2FA640(0.4652079939842224f, 0.32170501351356506f, 0.9943439960479736f, 0.0f);
        new (&cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_23) sColor_2FA640(0.17792600393295288f, 1.0f, 1.0f, 0.0f);
        new (&D_004FB070) sColor_2FA640(0.4411740005016327f, 0.41388601064682007f, 0.3211260139942169f, 0.4398239850997925f);
        new (&D_004FB080) sColor_2FA640(0.500997006893158f, 0.24849599599838257f, 1.0f, 1.0f);
        new (&D_004FB090) sColor_2FA640(0.27687299251556396f, 0.6395620107650757f, 0.13423900306224823f, 0.0f);
        new (&D_004FB0A0) sColor_2FA640(0.8936439752578735f, 0.5263469815254211f, 0.5051450133323669f, 0.8687300086021423f);
        new (&D_004FB0B0) sColor_2FA640(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FB0C0) sColor_2FA640(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_004FB0D0) sColor_2FA640(1.0f, 0.550000011920929f, 0.5350000262260437f, 0.550000011920929f);
        new (&D_004FB0E0) sColor_2FA640(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FB0F0) sColor_2FA640(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FB100) sColor_2FA640(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_004FB110) sColor_2FA640(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_004FB120) sColor_2FA640(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FB130) sColor_2FA640(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_004FB140) sColor_2FA640(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_004FB150) sColor_2FA640(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_004FB160) sColor_2FA640(1.0f, 0.7828119993209839f, 0.06171900033950806f, 0.03984399884939194f);
        new (&D_004FB170) sColor_2FA640(1.0f, 1.0f, 0.7988259792327881f, 0.0f);
        new (&D_004FB180) sColor_2FA640(0.9886710047721863f, 0.9230499863624573f, 0.34311699867248535f, 0.0f);
        new (&D_004FB190) sColor_2FA640(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FB1A0) sColor_2FA640(1.0f, 1.0f, 0.7976430058479309f, 0.0f);
        new (&D_004FB1B0) sColor_2FA640(1.0f, 0.9222670197486877f, 0.34179699420928955f, 0.0f);
        new (&D_004FB1C0) sColor_2FA640(1.0f, 0.7847639918327332f, 0.06054700165987015f, 0.04062499850988388f);
        new (&D_004FB1D0) sColor_2FA640(1.0f, 0.800000011920929f, 0.44999998807907104f, 1.0f);
        new (&D_004FB1E0) sColor_2FA640(1.0f, 0.3281260132789612f, 1.0f, 0.3539060056209564f);
        new (&D_004FB1F0) sColor_2FA640(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FB200) sColor_2FA640(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FB210) sColor_2FA640(1.0f, 0.8613290190696716f, 0.38124799728393555f, 0.0f);
        new (&D_004FB220) sColor_2FA640(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FB230) sColor_2FA640(1.0f, 0.3244380056858063f, 1.0f, 0.0f);
        new (&D_004FB240) sColor_2FA640(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FB250) sColor_2FA640(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004FB260) sColor_2FA640(0.7007060050964355f, 0.0f, 0.0f, 0.0f);
        new (&D_004FB270) sColor_2FA640(1.0f, 0.7828530073165894f, 0.06140600144863129f, 0.04146299883723259f);
        new (&D_004FB280) sColor_2FA640(1.0f, 0.32487601041793823f, 1.0f, 0.35280099511146545f);
        new (&D_004FB290) sColor_2FA640(1.0f, 1.0f, 0.7977359890937805f, 0.0f);
        new (&D_004FB2A0) sColor_2FA640(1.0f, 0.4937489926815033f, 1.0f, 0.49179700016975403f);
        new (&D_004FB2B0) sColor_2FA640(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004FB2C0) sColor_2FA640(1.0f, 0.800000011920929f, 1.0f, 0.800000011920929f);
        new (&D_004FB2D0) sColor_2FA640(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004FB2E0) sColor_2FA640(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004FB2F0) sColor_2FA640(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004FB300) sColor_2FA640(1.0f, 0.3273420035839081f, 1.0f, 0.35390499234199524f);
        new (&D_004FB310) sColor_2FA640(1.0f, 1.0f, 0.061000000685453415f, 0.039000000804662704f);
        new (&D_004FB320) sColor_2FA640(1.0f, 1.0f, 0.7999979853630066f, 0.0f);
        new (&D_004FB330) sColor_2FA640(1.0f, 0.9589840173721313f, 0.6143789887428284f, 0.0f);
        new (&D_004FB340) sColor_2FA640(1.0f, 0.9285150170326233f, 0.3399839997291565f, 0.0f);
        new (&D_004FB350) sColor_2FA640(1.0f, 0.8738250136375427f, 0.24931700527668f, 0.017578000202775f);
        new (&D_004FB360) sColor_2FA640(1.0f, 0.7843739986419678f, 0.06132800132036209f, 0.03945299983024597f);
        new (&D_004FB370) sColor_2FA640(1.0f, 0.0f, 1.0f, 0.0f);
        new (&D_004FB380) sColor_2FA640(1.0f, 1.0f, 0.0f, 0.0f);
    }
}
#endif

extern "C" void* func_002FA640(int, int);

//99.38%
INCLUDE_ASM("visualfx/worldlightman", func_002FAE18__FPv);
#ifdef SKIP_ASM
/**
 * Runs func_002FA640(1, 0xFFFF): a global constructor listed in the constructor table.
 *
 * @return nothing useful (func_002FA640 returns void)
 */
void* func_002FAE18(void* self)
{
    return func_002FA640(1, 0xffff);
}
#endif

