#include "common.h"
#include "ai/dangerman.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "main/updaterate.h"
#include "object/instancenode.h"
#include "visualfx/avalanche.h"
#include "world/instancerecord.h"
#include "world/world.h"

const float kDangerLevelExpirySecs = 1.0f;

//100%
INCLUDE_ASM("ai/dangerman", __10cDangerManP3cAI);
#ifdef SKIP_ASM
cDangerMan::cDangerMan(cAI* pAI)
{
    mpAI = pAI;
    Reset();
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", Update__10cDangerMan);
#ifdef SKIP_ASM
/** Tests one rider an update against the zones, lets the riders' levels run out and follows the tracked elements. */
void cDangerMan::Update()
{
    if (mpActiveList) {
        int zoneCheckAIIndex = mRiderIndexDangerZoneCheck;
        if (zoneCheckAIIndex >= mpAI->getNumRiders())
            zoneCheckAIIndex = 0;
        cRider* pRider = mpAI->getRider(zoneCheckAIIndex);
        tRiderDangerTrack* pCurrentRiderTrack = &mRiderDangerTrack[zoneCheckAIIndex];
        int baseDangerZoneLevel = 0;
        for (tDangerZoneTrack* pCurrDangerZone = mpActiveList; pCurrDangerZone;
             pCurrDangerZone = pCurrDangerZone->pNext) {
            if (pRider->isIntersecting(cWorld::getTheWorld()->getInstanceResource(pCurrDangerZone->rID))) {
                if (baseDangerZoneLevel < pCurrDangerZone->level)
                    baseDangerZoneLevel = pCurrDangerZone->level;
            }
        }
        if (baseDangerZoneLevel) {
            pCurrentRiderTrack->baseLevel = baseDangerZoneLevel;
            pCurrentRiderTrack->expiryTicksLeft = (int)(kDangerLevelExpirySecs * kFrameUpdateHz);
        }
        pCurrentRiderTrack->appliedLevel = CalcAppliedDangerLevel(zoneCheckAIIndex);
        // Retail bug: the next rider's index is never stored here, so only rider 0 is ever tested.
    }

    for (int currRider = 0; currRider < kMaxRiders; currRider++) {
        tRiderDangerTrack* pCurrentRiderTrack = &mRiderDangerTrack[currRider];
        if (pCurrentRiderTrack->baseLevel == 0)
            continue;
        if (--pCurrentRiderTrack->expiryTicksLeft == 0) {
            pCurrentRiderTrack->baseLevel = 0;
            pCurrentRiderTrack->appliedLevel = 0;
        }
    }

    if (mTrackedDangerElemNum) {
        int numTrackedProcessed = mTrackedDangerElemNum;
        for (int currElem = 0; currElem < kMaxDangerElems; currElem++) {
            if (numTrackedProcessed == 0)
                break;
            tDangerElemInfo* pCurrElem = &mTrackedDangerElems[currElem];
            if (pCurrElem->state == keDangerElemState_Dead)
                continue;
            numTrackedProcessed--;
            if (pCurrElem->state == keDangerElemState_Dying) {
                pCurrElem->endDelaySecsLeft -= kUpdateTime;
                if (pCurrElem->endDelaySecsLeft <= 0.0f) {
                    DeleteTrackedDangerElemRecord(pCurrElem);
                    continue;
                }
            }
            tInstanceRecord* pInstRec = cWorld::getTheWorld()->getInstanceResource(pCurrElem->rID);
            cInstanceNode* pInstNode = pInstRec->m_pActiveNode;
            if (pInstNode == 0 || pInstNode->isComplete()) {
                pCurrElem->state = keDangerElemState_Dying;
                continue;
            }
            t4Vector offset = pInstNode->getRootTransform()->row[3];
            pCurrElem->pos.x = offset.x;
            pCurrElem->pos.y = offset.y;
            pCurrElem->pos.z = offset.z;
        }
    }

    for (int currRider = 0; currRider < mpAI->getNumRiders(); currRider++) { // empty in retail
    }
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", Reset__10cDangerMan);
#ifdef SKIP_ASM
/** Forgets every element, zone and level. */
void cDangerMan::Reset()
{
    mTrackedDangerElemNum = 0;
    for (int currElem = 0; currElem < kMaxDangerElems; currElem++)
        mTrackedDangerElems[currElem].state = keDangerElemState_Dead;

    for (int currRider = 0; currRider < kMaxRiders; currRider++) {
        mRiderDangerTrack[currRider].baseLevel = 0;
        mRiderDangerTrack[currRider].appliedLevel = 0;
    }

    for (int currZone = 0; currZone < kMaxDangerZones - 1; currZone++)
        mDangerZoneTrackHeap[currZone].pNext = &mDangerZoneTrackHeap[currZone + 1];
    mDangerZoneTrackHeap[kMaxDangerZones - 1].pNext = 0;
    mpInactiveList = mDangerZoneTrackHeap;
    mpActiveList = 0;
    mRiderIndexDangerZoneCheck = 0;
    mNumActiveAvalanche = 0;
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", AddDangerElem__10cDangerManRC11tResourceIDff);
#ifdef SKIP_ASM
/** Tracks a live instance; one that is tracked already starts over. */
void cDangerMan::AddDangerElem(const tResourceID& rID, float radius, float onEndDelaySecs)
{
    cInstanceNode* pInstNode = cWorld::getTheWorld()->getInstanceResource(rID)->m_pActiveNode;
    if (pInstNode == 0 || pInstNode->isComplete())
        return;

    RemoveDangerElem(rID);
    for (int currElem = 0; currElem < kMaxDangerElems; currElem++) {
        tDangerElemInfo* pCurrElem = &mTrackedDangerElems[currElem];
        if (pCurrElem->state == keDangerElemState_Dead) {
            pCurrElem->state = keDangerElemState_Active;
            pCurrElem->rID = rID;
            pCurrElem->radius = radius;
            pCurrElem->endDelaySecsLeft = onEndDelaySecs;
            t4Vector offset = pInstNode->getRootTransform()->row[3];
            pCurrElem->pos.x = offset.x;
            pCurrElem->pos.y = offset.y;
            pCurrElem->pos.z = offset.z;
            mTrackedDangerElemNum++;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", RemoveDangerElem__10cDangerManRC11tResourceID);
#ifdef SKIP_ASM
void cDangerMan::RemoveDangerElem(const tResourceID& rID)
{
    if (mTrackedDangerElemNum) {
        int numTrackedProcessed = mTrackedDangerElemNum;
        for (int currElem = 0; currElem < kMaxDangerElems && numTrackedProcessed; currElem++) {
            tDangerElemInfo* pCurrElem = &mTrackedDangerElems[currElem];
            if (pCurrElem->state == keDangerElemState_Dead)
                continue;
            numTrackedProcessed--;
            if (pCurrElem->rID == rID) {
                DeleteTrackedDangerElemRecord(pCurrElem);
                return;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", AddDangerVolume__10cDangerManR11tResourceIDi);
#ifdef SKIP_ASM
/** A volume that is a zone already only gets another reference. Retail does not check for an empty inactive list. */
void cDangerMan::AddDangerVolume(tResourceID& rID, int level)
{
    for (tDangerZoneTrack* pCurrZone = mpActiveList; pCurrZone; pCurrZone = pCurrZone->pNext) {
        if (pCurrZone->rID == rID) {
            pCurrZone->refCount++;
            return;
        }
    }

    tDangerZoneTrack* pNewZone = mpInactiveList;
    mpInactiveList = pNewZone->pNext;
    pNewZone->rID = rID;
    pNewZone->level = level;
    pNewZone->refCount = 1;
    pNewZone->pNext = mpActiveList;
    mpActiveList = pNewZone;
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", RemoveDangerVolume__10cDangerManR11tResourceID);
#ifdef SKIP_ASM
/** Drops a reference; the last one ends the zone, and the last zone clears every rider's level. */
void cDangerMan::RemoveDangerVolume(tResourceID& rID)
{
    tDangerZoneTrack* pPrevZone = 0;
    for (tDangerZoneTrack* pCurrZone = mpActiveList; pCurrZone; pCurrZone = pCurrZone->pNext) {
        if (pCurrZone->rID == rID) {
            if (--pCurrZone->refCount == 0) {
                if (pPrevZone)
                    pPrevZone->pNext = pCurrZone->pNext;
                else
                    mpActiveList = pCurrZone->pNext;
                pCurrZone->pNext = mpInactiveList;
                mpInactiveList = pCurrZone;
                if (mpActiveList == 0) {
                    for (int currRider = 0; currRider < kMaxRiders; currRider++) {
                        mRiderDangerTrack[currRider].baseLevel = 0;
                        mRiderDangerTrack[currRider].appliedLevel = 0;
                    }
                }
            }
            return;
        }
        pPrevZone = pCurrZone;
    }
}
#endif

//100%
INCLUDE_ASM("ai/dangerman", GetRiderDangerLevel__C10cDangerMani);
#ifdef SKIP_ASM
int cDangerMan::GetRiderDangerLevel(int aiIndex) const
{
    return mRiderDangerTrack[aiIndex].appliedLevel;
}
#endif

#include "dangerman.inl"
