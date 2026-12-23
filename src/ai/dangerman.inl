// cDangerMan's inline functions. EA had them at the end of dangerman.cpp, after their callers, so the calls are real
// calls; ai/all_in_one_ai.cpp emits the functions.

const float kDangerAvalancheProximityLevel3 = 1200.446f;
const float kDangerAvalancheProximityLevel2 = 2999.697f;

inline void cDangerMan::DeleteTrackedDangerElemRecord(tDangerElemInfo* pElemInfo)
{
    pElemInfo->state = keDangerElemState_Dead;
    mTrackedDangerElemNum--;
}

/**
 * A running avalanche raises the level of a rider in a zone by how near it is. Otherwise a zone's level above 1 counts
 * only within a tracked element's radius.
 */
inline int cDangerMan::CalcAppliedDangerLevel(int aiIndex)
{
    int baseLevel = mRiderDangerTrack[aiIndex].baseLevel;
    cRider* pRider = mpAI->getRider(aiIndex);
    if (baseLevel == 0)
        return 0;

    t4Vector* riderPos = pRider->getPosition();
    if (mNumActiveAvalanche) {
        tAvalanchePositionalData avalanche = cAvalanche::getAvalancheDataByPosition(t3Vector(*riderPos));
        int proximityLevel = 1;
        if (avalanche.m_distance < kDangerAvalancheProximityLevel3)
            proximityLevel = 3;
        else if (avalanche.m_distance < kDangerAvalancheProximityLevel2)
            proximityLevel = 2;
        if (baseLevel < proximityLevel)
            return proximityLevel;
    }

    if (baseLevel < 2)
        return 1;
    if (mTrackedDangerElemNum == 0)
        return 1;
    int numTrackedProcessed = mTrackedDangerElemNum;
    for (int currElem = 0; currElem < kMaxDangerElems && numTrackedProcessed; currElem++) {
        tDangerElemInfo* pCurrElem = &mTrackedDangerElems[currElem];
        if (pCurrElem->state == keDangerElemState_Dead)
            continue;
        numTrackedProcessed--;

        float rr = pCurrElem->radius * pCurrElem->radius;
        float dx = pCurrElem->pos.x - riderPos->x;
        dx *= dx;
        if (dx > rr)
            continue;
        float dy = pCurrElem->pos.y - riderPos->y;
        dy *= dy;
        if (dy > rr)
            continue;
        float dz = pCurrElem->pos.z - riderPos->z;
        dz *= dz;
        if (!(dx + dy + dz > rr))
            return baseLevel;
    }
    return 1;
}
