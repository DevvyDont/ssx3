//Known file in project
#ifndef AI_DANGERMAN_H
#define AI_DANGERMAN_H
#pragma interface

// cDangerMan: how much danger each rider is in (cRider::updateDangerLevel asks). The world scripts give it up to 64
// danger elements (instances with a radius) and 64 danger zones (volumes with a level). One per cAI. Where the names
// and offsets come from: docs/classes/dangerman.md.

#include "layout.h"
#include "bx/math3d.h"
#include "world/worldcache.h" // tResourceID

struct cAI;

struct cDangerMan {
    enum eDangerElemState { keDangerElemState_Active = 0, keDangerElemState_Dying = 1, keDangerElemState_Dead = 2 };
    enum { kMaxDangerElems = 64, kMaxDangerZones = 64, kMaxRiders = 6 };

    // An instance that is dangerous to be near.
    struct tDangerElemInfo {
        float radius;                       // 0x00
        float endDelaySecsLeft;             // 0x04 how long it stays dangerous once its instance is gone
        eDangerElemState state;             // 0x08 dead: a free slot
        t3Vector pos;                       // 0x0C
        tResourceID rID;                    // 0x18

        tDangerElemInfo() : rID(tResourceID::Invalid()) {}
    };

    struct tRiderDangerTrack {
        int baseLevel;                      // 0x0 the highest level of the zones the rider was found in
        int appliedLevel;                   // 0x4 the level in force: CalcAppliedDangerLevel
        int expiryTicksLeft;                // 0x8
    };

    // A volume, a node of the inactive or the active list.
    struct tDangerZoneTrack {
        tResourceID rID;                    // 0x0
        int level;                          // 0x4
        int refCount;                       // 0x8
        tDangerZoneTrack* pNext;            // 0xC

        tDangerZoneTrack() : rID(tResourceID::Invalid()) {}
    };

    cAI* mpAI;                                          // 0x000
    tDangerElemInfo mTrackedDangerElems[kMaxDangerElems]; // 0x004
    int mTrackedDangerElemNum;                          // 0x704
    int mNumActiveAvalanche;                            // 0x708 cAvalanche counts it
    tRiderDangerTrack mRiderDangerTrack[kMaxRiders];    // 0x70C by AI index
    tDangerZoneTrack mDangerZoneTrackHeap[kMaxDangerZones]; // 0x754
    tDangerZoneTrack* mpInactiveList;                   // 0xB54
    tDangerZoneTrack* mpActiveList;                     // 0xB58
    int mRiderIndexDangerZoneCheck;                     // 0xB5C the rider Update tests against the zones

    cDangerMan(cAI* pAI) __asm__("cDangerMan_cDangerMan");
    void Update() __asm__("cDangerMan_Update");
    void Reset() __asm__("cDangerMan_Reset");
    void AddDangerElem(const tResourceID& rID, float radius, float onEndDelaySecs) __asm__("cDangerMan_AddDangerElem");
    void RemoveDangerElem(const tResourceID& rID) __asm__("cDangerMan_RemoveDangerElem");
    void AddDangerVolume(tResourceID& rID, int level) __asm__("cDangerMan_AddDangerVolume");
    void RemoveDangerVolume(tResourceID& rID) __asm__("cDangerMan_RemoveDangerVolume");
    int GetRiderDangerLevel(int aiIndex) const __asm__("cDangerMan_GetRiderDangerLevel");
    void DeleteTrackedDangerElemRecord(tDangerElemInfo* pElemInfo)
        __asm__("cDangerMan_DeleteTrackedDangerElemRecord__FPvT0");
    int CalcAppliedDangerLevel(int aiIndex) __asm__("cDangerMan_CalcAppliedDangerLevel");
};

CHECK_OFFSET(cDangerMan, mpAI, 0x000);
CHECK_OFFSET(cDangerMan, mTrackedDangerElems, 0x004);
CHECK_OFFSET(cDangerMan, mTrackedDangerElemNum, 0x704);
CHECK_OFFSET(cDangerMan, mNumActiveAvalanche, 0x708);
CHECK_OFFSET(cDangerMan, mRiderDangerTrack, 0x70C);
CHECK_OFFSET(cDangerMan, mDangerZoneTrackHeap, 0x754);
CHECK_OFFSET(cDangerMan, mpInactiveList, 0xB54);
CHECK_OFFSET(cDangerMan, mpActiveList, 0xB58);
CHECK_OFFSET(cDangerMan, mRiderIndexDangerZoneCheck, 0xB5C);
CHECK_SIZE(cDangerMan, 0xB60);

#endif /* AI_DANGERMAN_H */
