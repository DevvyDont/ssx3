#include "common.h"
#include "eefpu.h"
#include "pc_hook.h"
#include "vu0.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "be/beintaggression.h"
#include "bx/bxutil.h"
#include "ealib/ealib.h"
#include "main/updaterate.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"

// cAI's view of the riders as a group: who is near whom, who is after whom, and who is in front.

//100%
INCLUDE_ASM("ai/aigroup", InitGroupAI__3cAI);
#ifdef SKIP_ASM
void cAI::InitGroupAI()
{
    RefreshGroupAI();
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", RefreshGroupAI__3cAI);
#ifdef SKIP_ASM
/** Makes the riders strangers again, when some have come or gone. */
void cAI::RefreshGroupAI()
{
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        for (int j = 0; j < 6; j++) {
            Riders[i]->mRelations[j].mValid = i != j && j < NumberOfRidersAllocated && Riders[i]->isLoaded();
            if (j < NumberOfRidersAllocated)
                Riders[i]->mRelations[j].IsHuman = Riders[j]->isHuman();
            Riders[i]->mRelations[j].mDistance = 1.0e10f;
            Riders[i]->mRelations[j].mAngle = 0.0f;
            Riders[i]->mRelations[j].CollideTick = 0;
            Riders[i]->mRelations[j].OverlapTick = 0;
            Riders[i]->mRelations[j].PunchTick = 0;
            Riders[i]->mRelations[j].mAggressive = 0;
            Riders[i]->mRelations[j].LastTauntTick = 0;
        }
        int noRanking = -1;
        Riders[i]->TotalPathDistance = Riders[i]->getDistanceLeft();
        Riders[i]->PrevRanking = noRanking;
    }
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", UpdateGroupAI__3cAI);
#ifdef SKIP_ASM
/** Ten times a second: the places, and how far, in which direction and how friendly every rider is to every other. */
void cAI::UpdateGroupAI()
{
    if (AITick % (kFrameUpdateHz / 10) != 0)
        return;
    UpdateRankingPlacement();
    int NumberOfRealRiders = NumberOfRidersAllocated - NumberOfActorsAllocated;
    if (NumberOfRealRiders < 2)
        return;
    for (int i = 0; i < NumberOfRealRiders; i++) {
        Riders[i]->mRubberBandBehind = -50000.0f;
        Riders[i]->mRubberBandAhead = 50000.0f;
        for (int j = i + 1; j < NumberOfRealRiders; j++) {
            if (!Riders[i]->mRelations[j].mValid)
                continue;
            t4Vector delta = *Riders[i]->getPosition() - *Riders[j]->getPosition();
            float dist = SqrtF(delta.x * delta.x + delta.y * delta.y);
            float ang = ATan2F(delta.y, delta.x);
            Riders[i]->mRelations[j].mDistance = dist;
            Riders[j]->mRelations[i].mDistance = dist;
            Riders[i]->mRelations[j].mAngle = minradian(ang + 3.1415927f);
            Riders[j]->mRelations[i].mAngle = ang;
            if (cBEAggressionInterface_getThis()->getAggression(i, j) >= kAGG_MOD)
                Riders[i]->mRelations[j].mAggressive = 1;
            else
                Riders[i]->mRelations[j].mAggressive = 0;
        }
    }
    UpdateAggression();
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", UpdateAggression__3cAI);
#ifdef SKIP_ASM
/** Picks whom each rider is after: the last one it is angry enough with to chase. */
void cAI::UpdateAggression()
{
    if (NumberOfComputersAllocated <= 0)
        return;
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        Riders[i]->PissedOff = 0;
        Riders[i]->PissedAIIndex = -1;
        for (int j = 0; j < NumberOfRidersAllocated; j++) {
            if (i == j)
                continue;
            int curAgg = cBEAggressionInterface_getThis()->getAggression(i, j);
            if (curAgg == kAGG_CHASE) {
                Riders[i]->PissedOff = 1;
                Riders[i]->PissedAIIndex = j;
            }
            Riders[i]->PissedOffType = curAgg; // the last rider's level is the one that stays
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", UpdateRankingPlacement__3cAI);
#ifdef SKIP_ASM
/** Gives the riders their places by the distance left or by points, and tells the announcer who passed whom. */
void cAI::UpdateRankingPlacement()
{
    if (RaceRankType == AI_RR_None)
        return;
    if (!isAILoadedAndReady())
        return;
    int pos[8];
    int sort[8];
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        pos[i] = i;
        cRider* tempRider = Riders[i];
        switch (RaceRankType) {
        case AI_RR_DistToFinish:
            if (tempRider->mIsActor) {
                sort[i] = 0xFFFF;
            } else {
                // A place counts as 20 cm: two riders side by side don't change places every time.
                int isFinished = tempRider->mFinishTime >= 10.0f;
                if (isFinished)
                    sort[i] = -(int)(tempRider->getDistanceLeft() + (float)(tempRider->RaceRanking * 20));
                else
                    sort[i] = -(int)(tempRider->getDistanceLeft() + (float)(tempRider->RaceRanking * 20));
            }
            break;
        case AI_RR_TotalPoints:
            if (tempRider->mIsActor)
                sort[i] = -0xFFFF;
            else
                sort[i] = tempRider->mMetrix->Totals.TotalPoints;
            break;
        }
    }
    PC_HOOK(marathon_rank, this, sort); // PC: a Marathon Race's places by progress along the run (pc/net)
    SORT_shell(getNumRiders(), sort, pos);
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        if (Riders[pos[i]]->RaceRanking != i) {
            cRider* pNextPosRider = 0;
            cRider* pPrevPosRider = 0;
            if (i > 0)
                pPrevPosRider = Riders[pos[i - 1]];
            if (i < NumberOfRidersAllocated - 1)
                pNextPosRider = Riders[pos[i + 1]];
            cAudioInterface::bxAudio()->ChangePosition(Riders[pos[i]], pNextPosRider, pPrevPosRider,
                                                      Riders[pos[i]]->RaceRanking, i);
        }
        Riders[pos[i]]->RaceRanking = i;
    }
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", ridersOnPath__3cAIP7cAIPath);
#ifdef SKIP_ASM
/** Nothing calls it. */
int cAI::ridersOnPath(cAIPath* path)
{
    int count = 0;
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        if (Riders[i]->AIPath == path)
            count++;
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", aiRidersOnPath__3cAIP7cAIPath);
#ifdef SKIP_ASM
int cAI::aiRidersOnPath(cAIPath* path)
{
    int count = 0;
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        if (Riders[i]->isComputer()) {
            if (Riders[i]->AIPath == path)
                count++;
        }
    }
    return count;
}
#endif
