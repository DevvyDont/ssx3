#ifndef VISUALFX_WORLDLIGHTMAN_H
#define VISUALFX_WORLDLIGHTMAN_H

// cWorldLightMan: the light on the objects that move. It is worked out for a place and kept, and so are the lists of
// the lights around a place. docs/classes/worldlightman.md says where the names and offsets come from.

#include "layout.h"
#include "bx/math3d.h"
#include "world/worldview.h" /* tBoundBox */
#include "render/irradiance.h" /* cIrradiance */
#include "world/worldcache.h" /* tResourceID */
#include "bx/memory.h"
#include "animation/gameanimmap.h" /* tAnimID */

struct cBXNash;
struct cOverlapList;
struct sWorldLight;
struct tLightRecord;
struct tARGB;
struct tWorldPainterQuery;

// A world light's type (tLightRecord::m_eLightType).
enum eNEWLightType {
    eNEWLight_Directional = 0, eNEWLight_Spot = 1, eNEWLight_Point = 2, eNEWLight_Ambient = 3, eNEWLight_Num = 4,
    eNEWLight_Unknown = 5
};

struct tLightRecord {
    cTypedSpaceNode m_iIntersect;   // 0x00 its link in the octree (intersect/nash.h)
    int m_iFlags;                   // 0x0C 0x100: left out of the world
    int m_eLightType;               // 0x10 eNEWLightType
    float m_fIntensity;             // 0x14
    float m_fRGBIntensity;          // 0x18 how strong the colour is
    float m_fMaxDistance;           // 0x1C its reach
    float m_fvColor[3];             // 0x20
    float m_fvDirection[3];         // 0x2C
    float m_fvWorldPos[3];          // 0x38
    float m_fvMin[3];               // 0x44
    float m_fvMax[3];               // 0x50
    float mSpotInnerCos;            // 0x5C the cone where it is full
    float mSpotOuterCos;            // 0x60 and where it ends
    signed char m_cDecayRate;       // 0x64 the power it fades by with the distance: 1 to 3
    signed char m_cDropOff;         // 0x65 and from the middle of its cone
    char unk_066[0xA];              // 0x66 padding to the 0x70 record size
};

CHECK_OFFSET(tLightRecord, m_iIntersect, 0x00);
CHECK_OFFSET(tLightRecord, m_iFlags, 0x0C);
CHECK_OFFSET(tLightRecord, m_eLightType, 0x10);
CHECK_OFFSET(tLightRecord, m_fIntensity, 0x14);
CHECK_OFFSET(tLightRecord, m_fRGBIntensity, 0x18);
CHECK_OFFSET(tLightRecord, m_fMaxDistance, 0x1C);
CHECK_OFFSET(tLightRecord, m_fvColor, 0x20);
CHECK_OFFSET(tLightRecord, m_fvDirection, 0x2C);
CHECK_OFFSET(tLightRecord, m_fvWorldPos, 0x38);
CHECK_OFFSET(tLightRecord, m_fvMin, 0x44);
CHECK_OFFSET(tLightRecord, m_fvMax, 0x50);
CHECK_OFFSET(tLightRecord, mSpotInnerCos, 0x5C);
CHECK_OFFSET(tLightRecord, mSpotOuterCos, 0x60);
CHECK_OFFSET(tLightRecord, m_cDecayRate, 0x64);
CHECK_OFFSET(tLightRecord, m_cDropOff, 0x65);
CHECK_OFFSET(tLightRecord, unk_066, 0x66);
CHECK_SIZE(tLightRecord, 0x70);

// A cached world-light overlap list around a point.
struct tOverlapListNode {
    tResourceID RID;                // 0x000
    int iTick;                      // 0x004 when it was last used
    char unk_008[0x8];              // 0x008 padding (tBoundBox is 16-aligned)
    tBoundBox box;                  // 0x010 what the list covers
    cOverlapList* pOverlapList;     // 0x030
    char unk_034[0xC];              // 0x034 padding

    tOverlapListNode() : RID(tResourceID::Invalid()) {}
};

CHECK_OFFSET(tOverlapListNode, RID, 0x000);
CHECK_OFFSET(tOverlapListNode, iTick, 0x004);
CHECK_OFFSET(tOverlapListNode, unk_008, 0x008);
CHECK_OFFSET(tOverlapListNode, box, 0x010);
CHECK_OFFSET(tOverlapListNode, pOverlapList, 0x030);
CHECK_OFFSET(tOverlapListNode, unk_034, 0x034);
CHECK_SIZE(tOverlapListNode, 0x40);

// One instance's cached lighting.
struct tLightCacheEntry {
    tResourceID RID;                // 0x000 the object's
    int iTick;                      // 0x004 when it was last used
    char unk_008[0x8];              // 0x008 padding
    cIrradiance RTlightInfo;        // 0x010 the light on it
    t4Vector pos;                   // 0x0B0 where it was then
    tOverlapListNode* pOverlapNode; // 0x0C0
    char unk_0C4[0xC];              // 0x0C4 padding
    cIrradiance ObjIrradiance;      // 0x0D0 what the world painter alone says
    tLightCacheEntry* pNext;        // 0x170 the hash table's chain
    tLightCacheEntry* pPrev;        // 0x174
    char unk_178[0x8];              // 0x178 padding

    tLightCacheEntry() : RID(tResourceID::Invalid()) {}
};

CHECK_OFFSET(tLightCacheEntry, RID, 0x000);
CHECK_OFFSET(tLightCacheEntry, iTick, 0x004);
CHECK_OFFSET(tLightCacheEntry, unk_008, 0x008);
CHECK_OFFSET(tLightCacheEntry, RTlightInfo, 0x010);
CHECK_OFFSET(tLightCacheEntry, pos, 0x0B0);
CHECK_OFFSET(tLightCacheEntry, pOverlapNode, 0x0C0);
CHECK_OFFSET(tLightCacheEntry, unk_0C4, 0x0C4);
CHECK_OFFSET(tLightCacheEntry, ObjIrradiance, 0x0D0);
CHECK_OFFSET(tLightCacheEntry, pNext, 0x170);
CHECK_OFFSET(tLightCacheEntry, pPrev, 0x174);
CHECK_OFFSET(tLightCacheEntry, unk_178, 0x178);
CHECK_SIZE(tLightCacheEntry, 0x180);

struct cIrradiance;
struct t4Vector;
struct tInstanceRecord;

struct cWorldLightMan {
    cBXNash* m_pNash;               // 0x000
    tWorldPainterQuery* m_pWPQuery; // 0x004 for the light
    char unk_008[0x8];              // 0x008 padding (tOverlapListNode is 16-aligned)
    enum { kNumOverlapNodes = 8, kNumLightCacheEntries = 32, kLightCacheHashSize = 32 };    // (names ours)
    tOverlapListNode OverlapNodeList[kNumOverlapNodes]; // 0x010
    tLightCacheEntry LightCacheArray[kNumLightCacheEntries]; // 0x210
    tLightCacheEntry* LightCacheHashTable[kLightCacheHashSize]; // 0x3210 by the object's id
    unsigned int m_uiNumLightCacheEntry; // 0x3290
    char unk_3294[0xC];             // 0x3294 no retail access, then padding to the 16-aligned size

    void initLightCache();
    void purgeLightCache();
    void flushOverlapCache();
    cIrradiance* getRealTimeLights(tInstanceRecord* obj, int force);
    tLightCacheEntry* evictHashTableEntry(int priority);
    // Adds the strongest lights at a point to an irradiance set.
    void IntersectLights(const t4Vector& point, cOverlapList* overlapList, cIrradiance* irradiance, int max);
    // The lights strongest at a point, the strongest first; 0 where there are fewer.
    void IntersectLights(const t4Vector& point, cOverlapList* overlapList, tLightRecord** lights, int max);
    float GetIntensity(const t4Vector& point, const tLightRecord& lp);
    bool CalcLightDist(
            const t4Vector* point, const tLightRecord* light, float* outDist, float* outInvDist, float* outDot);
    tOverlapListNode* evictOverlapNode(int iCurrentTick);

    cWorldLightMan(cBXNash* pNash);
    ~cWorldLightMan();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

CHECK_OFFSET(cWorldLightMan, m_pNash, 0x000);
CHECK_OFFSET(cWorldLightMan, m_pWPQuery, 0x004);
CHECK_OFFSET(cWorldLightMan, unk_008, 0x008);
CHECK_OFFSET(cWorldLightMan, OverlapNodeList, 0x010);
CHECK_OFFSET(cWorldLightMan, LightCacheArray, 0x210);
CHECK_OFFSET(cWorldLightMan, LightCacheHashTable, 0x3210);
CHECK_OFFSET(cWorldLightMan, m_uiNumLightCacheEntry, 0x3290);
CHECK_OFFSET(cWorldLightMan, unk_3294, 0x3294);
CHECK_SIZE(cWorldLightMan, 0x32A0);

extern tAnimID kAnimIDInvalid_visualfx;
extern int kNullNameField_visualfx;
extern int kNullNameField_visualfx_word1;
extern tARGB ColourScale;
extern tARGB kDefaultGroundColour;
extern tARGB kDefaultLightMapColour;
extern tARGB kLens0Colour;
extern tARGB kLens1Colour;
extern tARGB kLens2Colour;
extern tARGB kLens3Colour;
extern tARGB kLens4Colour;
extern tARGB kLens5Colour;
extern tARGB kLens6Colour;
extern tARGB kLens7Colour;
extern tARGB kLens8Colour;
extern tARGB kSunColour;

#endif /* VISUALFX_WORLDLIGHTMAN_H */
