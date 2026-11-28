#include "common.h"
#include "worldpainter/worldpainterman.h"
#include "vtable.h"
#include "worldpainter/worldpainterquery.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "world/world.h"
//100%
INCLUDE_ASM("worldpainter/worldpainterqueryctor", cWorldPainterQuery_cWorldPainterQuery);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern char str_tWPIGD_MusicTrigger[];
extern char str_tWPIGD_Mix[];
extern char str_tWPIGD_Ambience[];
extern char str_tWPIGD_Speech[];
extern char str_tWPIGD_Camera[];
extern char str_tWPIGD_Fog[];
extern char str_tWPIGD_LightGlow[];
extern char str_tWPIGD_ScreenTint[];
extern char str_tWPIGD_SkyBox[];
extern char str_tWPIGD_Sun[];
extern char str_tWPIGD_Surface[];
extern char str_tWPIGD_Lighting[];
extern char str_tWPIGD_Weather[];
extern char str_tWPIGD_Danger[];

extern cWorldPainterQuery* cWorldPainterQuery_m_queryListStart_0410 __asm__("cWorldPainterQuery_m_queryListStart");

/**
 * Constructs a world painter query for a region type, creates the matching query implementation and links the
 * query into the global query list.
 *
 * Kinds kWPRID_MusicTrigger to kWPRID_Danger (0-13) get a new implementation in m_data: tWPIGD_MusicTrigger, Mix,
 * Ambience, Speech, Camera, Fog, LightGlow, ScreenTint, SkyBox, Sun, Surface, Lighting, Weather, Danger (each
 * allocated with its tag); other kinds leave it unset. Both distances m_x / m_y start at 4286578688.0, the integer
 * 0xFF800000 (the bit pattern of -infinity) converted to float. The query becomes the head of the list at
 * cWorldPainterQuery_m_queryListStart.
 *
 * @param type  the region type (On Tour tWorldPainterRegionType): low byte the layer, the id above it
 */
cWorldPainterQuery::cWorldPainterQuery(unsigned int type) : m_regionType(type, type >> 8)
{
    m_x = 4286578688.0f;
    m_y = 4286578688.0f;
    switch (m_regionType.m_id) {
    case kWPRID_MusicTrigger:
        m_data = new (str_tWPIGD_MusicTrigger, 0, 0) tWPInGameData_MusicTrigger;
        break;
    case kWPRID_Mix:
        m_data = new (str_tWPIGD_Mix, 0, 0) tWPInGameData_Mix;
        break;
    case kWPRID_Ambience:
        m_data = new (str_tWPIGD_Ambience, 0, 0) tWPInGameData_Ambience;
        break;
    case kWPRID_Speech:
        m_data = new (str_tWPIGD_Speech, 0, 0) tWPInGameData_Speech;
        break;
    case kWPRID_Camera:
        m_data = new (str_tWPIGD_Camera, 0, 0) tWPInGameData_Camera;
        break;
    case kWPRID_Fog:
        m_data = new (str_tWPIGD_Fog, 0, 0) tWPInGameData_Fog;
        break;
    case kWPRID_LightGlow:
        m_data = new (str_tWPIGD_LightGlow, 0, 0) tWPInGameData_LightGlow;
        break;
    case kWPRID_ScreenTint:
        m_data = new (str_tWPIGD_ScreenTint, 0, 0) tWPInGameData_ScreenTint;
        break;
    case kWPRID_SkyBox:
        m_data = new (str_tWPIGD_SkyBox, 0, 0) tWPInGameData_SkyBox;
        break;
    case kWPRID_Sun:
        m_data = new (str_tWPIGD_Sun, 0, 0) tWPInGameData_Sun;
        break;
    case kWPRID_Surface:
        m_data = new (str_tWPIGD_Surface, 0, 0) tWPInGameData_Surface;
        break;
    case kWPRID_Lighting:
        m_data = new (str_tWPIGD_Lighting, 0, 0) tWPInGameData_Lighting;
        break;
    case kWPRID_Weather:
        m_data = new (str_tWPIGD_Weather, 0, 0) tWPInGameData_Weather;
        break;
    case kWPRID_Danger:
        m_data = new (str_tWPIGD_Danger, 0, 0) tWPInGameData_Danger;
        break;
    }
    m_next = (cWorldPainterQuery*)cWorldPainterQuery_m_queryListStart_0410;
    cWorldPainterQuery_m_queryListStart_0410 = this;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterqueryctor", _$_18cWorldPainterQuery);
#ifdef SKIP_ASM
void operator_delete(int* p);

extern cWorldPainterQuery* cWorldPainterQuery_m_queryListStart;

/**
 * Destroys a world painter query: frees its data and unlinks it from the global query list
 * (cWorldPainterQuery_m_queryListStart).
 *
 * When the query is not the list's head the list is walked until the entry before it; the null test after that walk
 * is useless (the walk dereferences each entry first). The inline tWorldPainterQuery destructor then restores the
 * base vtable (tWorldPainterQuery_vtbl), and the object is freed when asked.
 */
cWorldPainterQuery::~cWorldPainterQuery()
{
    operator_delete((int*)m_data);
    cWorldPainterQuery* query = cWorldPainterQuery_m_queryListStart;
    if (query == this) {
        cWorldPainterQuery_m_queryListStart = m_next;
    } else {
        while (query->m_next != this) {
            query = query->m_next;
        }
        if (query != 0) {
            query->m_next = m_next;
        }
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterqueryctor", cWorldPainterQuery_queryPosition);
#ifdef SKIP_ASM
extern int cWorldPainterMan_m_iCurrSection;

// PORT: PS2 sqrt.s asm helper; use sqrtf on PC.
static inline float Sqrt_0778(float x)
{
    float r;
    __asm__("sqrt.s %0,%1" : "=f"(r) : "f"(x));
    return r;
}

struct sHit_0778 {
    unsigned int key;
    float* data;
};

// PORT: cWorldPainterQuery_lookupRegion takes (self, list); this caller also passes the query point in $f12/$f13.
extern "C" sHit_0778* cWorldPainterQuery_lookupRegion_q(void* self, void* list, float x, float z) __asm__("cWorldPainterQuery_lookupRegion");

struct sOutVt_0778 {
    short delta;
    short index;
    void* fn;
};

typedef void (*tEnd_0778)(void*);
typedef int (*tTest_0778)(void*, float*);
typedef void (*tSet_0778)(void*, float*, float);


struct sLayer_0778 {
    char pad_0x0[0x4];
    int count;              // 0x4
    void* cells[1];         // 0x8
};



static inline int valid_0778(cWorldPainterSection* e)
{
    return e->m_iState == kWPSection_Resolved && ((sLayer_0778*)e->m_pWPHeader) != 0
           && ((sLayer_0778*)e->m_pWPHeader)->count > 0;
}

static inline void end_0778(tWPInGameData* o)
{
    o->setDefaults();
}

static inline void set_0778(tWPInGameData* o, float* d, float v)
{
    o->blend((const tWPData*)d, v);
}

/**
 * Looks up the world painter layer value under a position and blends it into the query's result, tracking the
 * distance travelled.
 *
 * The result's value is -99999 before the first query; later queries add the distance from the previous (x, z). The
 * cell of the query's layer (id low byte) in the painter map (World +0x8) at cWorldPainterMan_m_iCurrSection is searched for (x, z)
 * (cWorldPainterQuery_lookupRegion); a hit with another key (id >> 8) returns the result unchanged, a missing cell or hit ends the
 * result (end_0778). The first hit sets the data with weight -1 and the distance 0. Later hits use @p blend as the
 * weight; with @p blend == -99999 the weight is 1 (and the distance resets) when the hit's first value lies between 0
 * and the distance travelled, else minus that value. The while loop never repeats (cWorldPainterMan_m_iCurrSection is not advanced).
 *
 * @param x  the world x
 * @param z  the world z (On Tour fy)
 * @param blend  the blend weight, or -99999 for the distance rule (On Tour blend)
 * @return the query's result (On Tour const tWPInGameData*)
 */
const tWPInGameData* cWorldPainterQuery::queryPosition(float x, float z, float blend)
{
    int first = 1;
    cWorldPainterMan* map = SSXApp->Game->World->m_pWorldPainterMan;
    if (m_data->m_wpTravelDistance != -99999.0f) {
        first = 0;
    }
    if (!first) {
        float dx = m_x - x;
        float dz = m_y - z;
        m_data->m_wpTravelDistance += Sqrt_0778(dx * dx + dz * dz);
    }
    int idx = cWorldPainterMan_m_iCurrSection;
    m_x = x;
    m_y = z;
    while (valid_0778(&(map->m_pCache)[idx])) {
        cWorldPainterSection* entry = (cWorldPainterSection*)((char*)map->m_pCache + idx * (int)sizeof(cWorldPainterSection));
        void* cell = ((sLayer_0778*)entry->m_pWPHeader)->cells[*(unsigned char*)&(*(unsigned int*)&m_regionType)];
        if (cell == 0) {
            if (first) {
                end_0778((m_data));
            }
            break;
        }
        sHit_0778* hit = cWorldPainterQuery_lookupRegion_q(this, cell, m_x, m_y);
        if (hit == 0) {
            break;
        }
        if (hit->key != ((*(unsigned int*)&m_regionType) >> 8)) {
            return (m_data);
        }
        if (((tTest_0778)((sOutVt_0778*)VPTR_OF(tWPInGameData,
                (m_data)))[68].fn)((char*)(m_data) + ((sOutVt_0778*)VPTR_OF(tWPInGameData, (m_data)))[68].delta,
                hit->data)) {
            m_data->m_wpTravelDistance = 0.0f;
        }
        if (first) {
            set_0778((m_data), hit->data, -1.0f);
            m_data->m_wpTravelDistance = 0.0f;
            return (m_data);
        }
        if (blend == -99999.0f) {
            blend = 0.0f;
            float layerValue = *hit->data;
            if (blend <= layerValue && layerValue <= m_data->m_wpTravelDistance) {
                set_0778((m_data), hit->data, 1.0f);
                m_data->m_wpTravelDistance = blend;
            } else {
                set_0778((m_data), hit->data, -*hit->data);
            }
        } else {
            set_0778((m_data), hit->data, blend);
        }
        return (m_data);
    }
    end_0778((m_data));
    return (m_data);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterqueryctor", cWorldPainterQuery_lookupRegion);
#ifdef SKIP_ASM
struct cWorldPainterQuery_lookupRegion_sItem {
    int a;
    int b;
};

struct cWorldPainterQuery_lookupRegion_sList {
    int field_0x0;
    int field_0x4;
    cWorldPainterQuery_lookupRegion_sItem* items;
};

extern "C" int cWorldPainterLayer_getQuadTreeContents(cWorldPainterQuery_lookupRegion_sList* list);

/**
 * Returns the region a layer paints at a position: m_pRegions[i] for the index its quad tree's leaf holds.
 *
 * On Tour's lookupRegion takes (pWPLayer, fx, fy); here the position is not declared and stays in $f12/$f13 for
 * cWorldPainterLayer_getQuadTreeContents, which reads the leaf's second word.
 *
 * @param list  the world-painter layer (On Tour cWorldPainterLayer* pWPLayer)
 * @return the region (On Tour const tWPRegion*), or 0 when the index is cWorldPainterLayer::kNoRegion (-1)
 */
extern "C" cWorldPainterQuery_lookupRegion_sItem* cWorldPainterQuery_lookupRegion(cWorldPainterQuery* self, cWorldPainterQuery_lookupRegion_sList* list)
{
    int i = cWorldPainterLayer_getQuadTreeContents(list);
    return (i != cWorldPainterLayer::kNoRegion) ? &list->items[i] : 0;
}
#endif

