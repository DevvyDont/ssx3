#include "common.h"
#include "bx/appman.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/matrixvu.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "eefpu.h"
#include "intersect/overlaplist.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/irradiance.h"
#include "visualfx/renderstateman.h"
#include "visualfx/worldlightman.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "worldpainter/regiontypes.h"
#include "worldpainter/worldpainterman.h"
#include "worldpainter/worldpainterquery.h"

//100%
INCLUDE_ASM("visualfx/worldlightman", getRealTimeLights);
#ifdef SKIP_ASM
WPR_DECLARE(visualfx)

extern "C" cIrradiance* getRealTimeLights(tInstanceRecord* litObject)
{
    return SSXApp->Game->WorldLightMan->getRealTimeLights(litObject, (litObject->m_iFlags >> 12) & 1);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", __14cWorldLightManP7cBXNash);
#ifdef SKIP_ASM
cWorldLightMan::cWorldLightMan(cBXNash* pNash)
{
    m_pNash = pNash;
    initLightCache();
    m_pWPQuery = SSXApp->Game->World->m_pWorldPainterMan->getQuery(kWPR_Lighting_visualfx);
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", _$_14cWorldLightMan);
#ifdef SKIP_ASM
cWorldLightMan::~cWorldLightMan()
{
    delete m_pWPQuery;
    purgeLightCache();
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", initLightCache__14cWorldLightMan);
#ifdef SKIP_ASM
void cWorldLightMan::initLightCache()
{
    unsigned int i;
    for (i = 0; i < kNumOverlapNodes; i++) {
        OverlapNodeList[i].RID = tResourceID::Invalid();
        OverlapNodeList[i].iTick = 0;
        OverlapNodeList[i].pOverlapList = new ("RTLOverlapList", 0x20000000, 0) cOverlapList(m_pNash);
    }
    for (i = 0; i < kNumLightCacheEntries; i++) {
        LightCacheArray[i].iTick = 0;
        LightCacheArray[i].RID = tResourceID::Invalid();
        LightCacheArray[i].pos = t4vect_Zero;
        LightCacheArray[i].pOverlapNode = 0;
        LightCacheArray[i].pNext = 0;
        LightCacheArray[i].pPrev = 0;
    }
    m_uiNumLightCacheEntry = 0;
    for (i = 0; i < kLightCacheHashSize; i++) {
        LightCacheHashTable[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", purgeLightCache__14cWorldLightMan);
#ifdef SKIP_ASM
void cWorldLightMan::purgeLightCache()
{
    for (unsigned int i = 0; i < kNumOverlapNodes; i++) {
        delete OverlapNodeList[i].pOverlapList;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", getRealTimeLights__14cWorldLightManP15tInstanceRecordi);
#ifdef SKIP_ASM
extern "C" void cInstanceNode_buildMeshMat(tInstanceRecord* instance, int mesh, t4Matrix* out);

static inline void getInstancePosition(tInstanceRecord* instance, t4Vector& pos)
{
    if (instance->m_pActiveNode != 0) {
        t4MatrixVU matrix;
        cInstanceNode_buildMeshMat(instance, 0, &matrix);
        pos = matrix.getOffset();
    } else {
        pos = static_cast<const t4MatrixVU&>(as4Matrix(instance->m_fmTransform)).getOffset();
    }
}

// The painter's irradiance name, which becomes the set's number the first time.
static inline const cIrradiance& resolve(const tWPNameField& name)
{
    tWPNameField& field = const_cast<tWPNameField&>(name);
    if (field.m_nameId[1] != tWPNameField::kResolved) {
        field.m_nameId[0] = cIrradianceDataBase::TheDataBase.GetIDByName(field.m_name);
        field.m_nameId[1] = tWPNameField::kResolved;
    }
    return *cIrradianceDataBase::TheDataBase.Get(field.m_nameId[0]);
}

static inline void link(tLightCacheEntry** table, int slot, tLightCacheEntry* entry)
{
    tLightCacheEntry** head = table + slot;
    tLightCacheEntry* first = *head;
    entry->pPrev = 0;
    entry->pNext = first;
    if (first != 0) {
        first->pPrev = entry;
    }
    *head = entry;
}

// The light on an object: what the world painter says for the place, and the strongest four of the lights around it. It
// is kept, and worked out again only for an object that @p moving says may have moved: the lights after 10 units, the
// painter's part after 500. The lists of what is around a place are kept too, for a box of 1000 units each way.
cIrradiance* cWorldLightMan::getRealTimeLights(tInstanceRecord* obj, int moving)
{
    int slot = (obj->m_RID >> 8) & (kLightCacheHashSize - 1);
    int found = 0;
    tLightCacheEntry* entry;
    for (entry = LightCacheHashTable[slot]; entry != 0; entry = entry->pNext) {
        if (entry->RID.m_uiRID == obj->m_RID) {
            found = 1;
            break;
        }
    }
    int tick = cAppMan_TheAppMan->TimerTick;
    if (!found) {
        if (m_uiNumLightCacheEntry < kNumLightCacheEntries) {
            entry = &LightCacheArray[m_uiNumLightCacheEntry++];
        } else {
            entry = evictHashTableEntry(tick);
        }
        entry->RID.m_uiRID = obj->m_RID;
        link(LightCacheHashTable, slot, entry);
    }
    entry->iTick = tick;
    int newPlace = 0;
    int moved = 0;
    t4Vector pos;
    if (!found) {
        newPlace = 1;
        moved = 1;
        getInstancePosition(obj, pos);
    } else if (moving) {
        getInstancePosition(obj, pos);
        float distance = Vec4Length(pos - entry->pos);
        if (10.0f < distance) moved = 1;
        if (500.0f < distance) newPlace = 1;
    }
    if (moved) {
        entry->pos = pos;
        int rebuild = 0;
        if (entry->pOverlapNode == 0 || entry->pOverlapNode->RID != entry->RID) {
            entry->pOverlapNode = evictOverlapNode(entry->iTick);
            entry->pOverlapNode->RID = entry->RID;
            rebuild = 1;
        }
        entry->pOverlapNode->iTick = entry->iTick;
        if (!rebuild) {
            const tBoundBox& box = entry->pOverlapNode->box;
            int inside = 0;
            if (box.MinPoint.x < entry->pos.x && entry->pos.x < box.MaxPoint.x && box.MinPoint.y < entry->pos.y &&
                entry->pos.y < box.MaxPoint.y && box.MinPoint.z < entry->pos.z && entry->pos.z < box.MaxPoint.z) {
                inside = 1;
            }
            if (!inside) rebuild = 1;
        }
        if (rebuild) {
            float extent = 1000.0f;
            entry->pOverlapNode->box = tBoundBox(entry->pos - t4Vector(extent, extent, extent, 0.0f),
                                                 entry->pos + t4Vector(extent, extent, extent, 0.0f));
            entry->pOverlapNode->pOverlapList->gettyped(entry->pOverlapNode->box);
        }
        if (newPlace) {
            if (cRenderStateMan::m_hasCustomIrradiance != 0) {
                entry->ObjIrradiance = cRenderStateMan::getCustomIrradiance();
            } else {
                m_pWPQuery->queryPosition(entry->pos.x, entry->pos.y, -99999.0f);
                const tWPNameField* name = &m_pWPQuery->m_data->ObjectIrradianceName();
                if (name->m_name[0] != 0) {
                    entry->ObjIrradiance = resolve(*name);
                } else {
                    name = &m_pWPQuery->m_data->LightIrradianceName();
                    if (name->m_name[0] != 0) {
                        entry->ObjIrradiance = resolve(*name);
                    } else {
                        entry->ObjIrradiance =
                            *cIrradianceDataBase::TheDataBase.Get(cIrradianceDataBase::mDefaultId);
                    }
                }
            }
        }
        entry->RTlightInfo = entry->ObjIrradiance;
        IntersectLights(entry->pos, entry->pOverlapNode->pOverlapList, &entry->RTlightInfo, 4);
    }
    return &entry->RTlightInfo;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", flushOverlapCache__14cWorldLightMan);
#ifdef SKIP_ASM
// The lists hold what is in the octree, so they go when that changes.
void cWorldLightMan::flushOverlapCache()
{
    for (unsigned int i = 0; i < kNumOverlapNodes; i++) {
        OverlapNodeList[i].RID = tResourceID::Invalid();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", evictHashTableEntry__14cWorldLightMani);
#ifdef SKIP_ASM
// Takes the entry not used for longest out of the table, for another object.
tLightCacheEntry* cWorldLightMan::evictHashTableEntry(int iCurrentTick)
{
    tLightCacheEntry* pEntry = 0;
    int iOldest = iCurrentTick + 1;
    for (unsigned int i = 0; i < kNumLightCacheEntries; i++) {
        int iTick = LightCacheArray[i].iTick;
        if (iTick < iOldest) {
            iOldest = iTick;
            pEntry = &LightCacheArray[i];
        }
    }
    int slot = pEntry->RID.m_bfRID.m_uiUID & (kLightCacheHashSize - 1);
    if (pEntry->pPrev == 0) {
        LightCacheHashTable[slot] = pEntry->pNext;
        if (pEntry->pNext != 0) {
            pEntry->pNext->pPrev = 0;
        }
    } else {
        if (pEntry->pNext == 0) {
            pEntry->pPrev->pNext = 0;
        } else {
            pEntry->pPrev->pNext = pEntry->pNext;
            pEntry->pNext->pPrev = pEntry->pPrev;
        }
    }
    return pEntry;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", evictOverlapNode__14cWorldLightMani);
#ifdef SKIP_ASM
// A free list, or the one not used for longest.
tOverlapListNode* cWorldLightMan::evictOverlapNode(int iCurrentTick)
{
    tOverlapListNode* pNode = 0;
    int iOldest = iCurrentTick + 1;
    for (unsigned int i = 0; i < kNumOverlapNodes; i++) {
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
INCLUDE_ASM("visualfx/worldlightman", IntersectLights__14cWorldLightManRC8t4VectorP12cOverlapListP11cIrradiancei);
#ifdef SKIP_ASM
void cWorldLightMan::IntersectLights(const t4Vector& point, cOverlapList* overlapList, cIrradiance* irradiance, int max)
{
    tLightRecord* lights[32];
    IntersectLights(point, overlapList, lights, max);
    for (int i = 0; i < max; i++) {
        if (lights[i] != 0) {
            irradiance->addWorldLight(point, lights[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", IntersectLights__14cWorldLightManRC8t4VectorP12cOverlapListPP12tLightRecordi);
#ifdef SKIP_ASM
void cWorldLightMan::IntersectLights(const t4Vector& point, cOverlapList* overlapList, tLightRecord** lights, int max)
{
    float intensities[32];
    int count = 0;
    for (int i = 0; i < max; i++) {
        lights[i] = 0;
        intensities[i] = 0.0f;
    }
    float weakest = 0.0f;
    unsigned int numTyped = overlapList->numtyped;
    for (unsigned int j = 0; j < numTyped; j++) {
        tLightRecord* light = (tLightRecord*)overlapList->typed[j];     // if its node says so
        if (light->m_iIntersect.type == kSNT_Light) {
            float intensity = GetIntensity(point, *light);
            if (weakest < intensity) {
                int place;
                for (place = 0; place < count && intensity < intensities[place]; place++) {
                }
                if (place < max) {
                    count += count < max;
                    for (int i = count - 1; place < i; i--) {
                        lights[i] = lights[i - 1];
                        intensities[i] = intensities[i - 1];
                    }
                    lights[place] = light;
                    intensities[place] = intensity;
                }
                weakest = intensities[max - 1];
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", GetIntensity__14cWorldLightManRC8t4VectorRC12tLightRecord);
#ifdef SKIP_ASM
// cGraphicsMan's on On Tour. A light that reaches far fades out over its last 1250 units.
static inline float adjustDistanceIntensity(float distance, float maxDistance)
{
    if (maxDistance < 5000.0f || distance <= 3750.0f) {
        return 1.0f;
    }
    return 1.0f - (distance - 3750.0f) * (1.0f / 1250.0f);
}

// How much of a light is left, by the distance's inverse: all of it for the first 100 units.
static inline float getIntensityInv(float invDistance, int decayRate)
{
    float inv = invDistance * 100.0f;
    if (inv < 1.0f) {
        switch (decayRate) {
        case 1:
            return inv;
        case 2:
            return inv * inv;
        case 3:
            return inv * inv * inv;
        }
    }
    return 1.0f;
}

static inline float powi(float x, int n)
{
    if (x == 0.0f) {
        return 0.0f;
    }
    if (n < 0) {
        x = 1.0f / x;
        n = -n;
    }
    float result = 1.0f;
    while (n) {
        if (n & 1) result *= x;
        n >>= 1;
        x *= x;
    }
    return result;
}

static inline float calcLightPowf(float x, int n)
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
        return powi(x, n);
    }
}

// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// How strong the light is at a point.
float cWorldLightMan::GetIntensity(const t4Vector& point, const tLightRecord& light)
{
    float distance;
    float invDistance;
    float cosine;
    float fade;
    float amount;
    switch (light.m_eLightType) {
    case eNEWLight_Directional:
        return light.m_fRGBIntensity;
    case eNEWLight_Spot:
        if (CalcLightDist(&point, &light, &distance, &invDistance, &cosine)) {
            if (cosine >= light.mSpotOuterCos) {
                fade = adjustDistanceIntensity(distance, light.m_fMaxDistance);
                amount = getIntensityInv(invDistance, light.m_cDecayRate) * light.m_fIntensity * fade;
                if (light.mSpotInnerCos <= cosine) {
                    amount *= calcLightPowf(cosine, light.m_cDropOff);
                } else {
                    amount *= calcLightPowf(light.mSpotInnerCos, light.m_cDropOff);
                    amount *= (cosine - light.mSpotOuterCos) / (light.mSpotInnerCos - light.mSpotOuterCos);
                }
                return light.m_fRGBIntensity * amount;
            }
        }
        break;
    case eNEWLight_Point:
        if (CalcLightDist(&point, &light, &distance, &invDistance, 0)) {
            fade = adjustDistanceIntensity(distance, light.m_fMaxDistance);
            amount = getIntensityInv(invDistance, light.m_cDecayRate) * light.m_fIntensity * fade;
            return light.m_fRGBIntensity * amount;
        }
        break;
    case eNEWLight_Ambient:
        return 0.0f;
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/worldlightman", CalcLightDist__14cWorldLightManPC8t4VectorPC12tLightRecordPfN23);
#ifdef SKIP_ASM
// False if the point is out of the light's reach. @p outDot: the cosine of the angle to the light's direction.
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
