#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "ai/riderhandler.h"
#include "be/beintoption.h"
#include "animation/rideranimbase.h"
#include "ai/rideranim.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "main/game.h"
#include "ai/ai.h"
#include "object/instancenode.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "visualfx/splashfx.h"
#include "bx/math3d.h"
#include "replay/frameptr.h"
#include "be/beintnewrace.h"
#include "be/beintaggression.h"
#include "be/beintbagt.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "replay/replay.h"
#include "bx/cubicspline.h"
#include "bx/memory.h"
#include "ealib/ealib.h"
#include "sound/audiointerface.h"

#ifdef SKIP_ASM
extern "C" int cAI_aiRidersOnPath(cAI* self, cAIPath* path);
#endif

extern "C" void cAI_RefreshGroupAI(void* self);

//100%
INCLUDE_ASM("ai/aigroup", cAI_InitGroupAI__FPv);
#ifdef SKIP_ASM
/**
 * Initialises the group AI: just calls cAI_RefreshGroupAI.
 *
 * Called from cAI_commonInit.
 */
void cAI::InitGroupAI()
{
    RefreshGroupAI();
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", cAI_RefreshGroupAI);
#ifdef SKIP_ASM
/**
 * Rebuilds every race rider's relation table (mRelations) after the AI's rider list changes.
 *
 * For rider i and slot j it sets mValid when j != i, j is a race rider and cRider_isLoaded() holds for rider
 * i (not j); fills IsHuman with rider j's isHuman(); sets mDistance to 1e10 and clears mAngle and the
 * five words after it. It then stores the rider's distance left (cRider_getDistanceLeft) in TotalPathDistance and
 * sets PrevRanking to -1.
 */
void cAI::RefreshGroupAI()
{
    int i;
    for (i = 0; i < NumberOfRidersAllocated; i++)
    {
        int j;
        for (j = 0; j < 6; j++)
        {
            Riders[i]->mRelations[j].mValid = i != j && j < NumberOfRidersAllocated && Riders[i]->isLoaded();
            if (j < NumberOfRidersAllocated)
            {
                Riders[i]->mRelations[j].IsHuman = Riders[j]->isHuman();
            }
            Riders[i]->mRelations[j].mDistance = 1.0e10f;
            Riders[i]->mRelations[j].mAngle = 0.0f;
            Riders[i]->mRelations[j].CollideTick = 0;
            Riders[i]->mRelations[j].OverlapTick = 0;
            Riders[i]->mRelations[j].PunchTick = 0;
            Riders[i]->mRelations[j].mAggressive = 0;
            Riders[i]->mRelations[j].LastTauntTick = 0;
        }
        int none = -1;
        Riders[i]->TotalPathDistance = Riders[i]->getDistanceLeft();
        Riders[i]->PrevRanking = none;
    }
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", cAI_UpdateGroupAI);
#ifdef SKIP_ASM
extern "C" void cAI_UpdateAggression(cAI* self);
extern "C" void cAI_UpdateRankingPlacement(cAI* self);


static inline float atan2_0010F560(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f) {
            return y;
        }
        if (y >= 0.0f) {
            return 1.5707964f;
        }
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f) {
            a += 3.1415927f;
        } else {
            a -= 3.1415927f;
        }
    }
    return a;
}

static inline float wrap_0010F560(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

/**
 * Updates every rider's view of its opponents every sixth tick: distance, bearing and whether they are aggressive.
 *
 * Runs when AITick % 6 == 0. Calls cAI_UpdateRankingPlacement (On Tour cAI::UpdateRankingPlacement) first, then works on the first
 * NumberOfRidersAllocated - NumberOfActorsAllocated riders (at least 2): each rider's mRubberBandBehind /
 * mRubberBandAhead pair is reset to -50000/50000, and for each valid pair (i, j) (rider i's mRelations[j].mValid set)
 * it stores the planar distance in both records, the bearing from j to i in j's record and the opposite bearing
 * (wrapped to -pi..pi) in i's, and marks the pair aggressive when cBEAggressionInterface_getAggression (On Tour
 * getAggression) is at least 2.
 *
 * Ends with cAI_UpdateAggression (On Tour cAI::UpdateAggression).
 */
void cAI::UpdateGroupAI()
{
    if (AITick % 6 != 0) {
        return;
    }
    UpdateRankingPlacement();
    int n = NumberOfRidersAllocated - NumberOfActorsAllocated;
    if (n < 2) {
        return;
    }
    for (int i = 0; i < n; i++) {
        Riders[i]->mRubberBandBehind = -50000.0f;
        Riders[i]->mRubberBandAhead = 50000.0f;
        for (int j = i + 1; j < n; j++) {
            if (Riders[i]->mRelations[j].mValid == 0) {
                continue;
            }
            t4Vector delta = Vec4Sub(*Riders[i]->getPosition(), *Riders[j]->getPosition());
            float dist;
            float dx = delta.x;
            float dy = delta.y;
            float sq = dx * dx + dy * dy;
            dist = SqrtF(sq);
            float ang = atan2_0010F560(dy, dx);
            Riders[i]->mRelations[j].mDistance = dist;
            Riders[j]->mRelations[i].mDistance = dist;
            Riders[i]->mRelations[j].mAngle = wrap_0010F560(ang + 3.1415927f);
            Riders[j]->mRelations[i].mAngle = ang;
            if (((cBEAggressionInterface*)cBEAggressionInterface_getThis())->getAggression(i, j) >= 2) {
                Riders[i]->mRelations[j].mAggressive = 1;
            } else {
                Riders[i]->mRelations[j].mAggressive = 0;
            }
        }
    }
    UpdateAggression();
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", cAI_UpdateAggression);
#ifdef SKIP_ASM
/**
 * Refreshes each rider's aggression toward the others and picks a chase target.
 *
 * Skipped when NumberOfComputersAllocated is 0. For each rider i of NumberOfRidersAllocated: clears its chase flag
 * (PissedOff) and target (PissedAIIndex = -1), then for every other rider j stores cBEAggressionInterface_getAggression
 * (On Tour cBEAggressionInterface::getAggression(i, j)) in PissedOffType and, at kAGG_CHASE, sets the chase flag and
 * target j. Only the last j's level survives in PissedOffType (likely an oversight).
 */
void cAI::UpdateAggression()
{
    if (NumberOfComputersAllocated <= 0) return;
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        Riders[i]->PissedOff = 0;
        Riders[i]->PissedAIIndex = -1;
        for (int j = 0; j < NumberOfRidersAllocated; j++)
        {
            if (i == j) continue;
            int curAgg = ((cBEAggressionInterface*)cBEAggressionInterface_getThis())->getAggression(i, j);
            if (curAgg == kAGG_CHASE)
            {
                Riders[i]->PissedOff = 1;
                Riders[i]->PissedAIIndex = j;
            }
            Riders[i]->PissedOffType = curAgg;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", cAI_UpdateRankingPlacement);
#ifdef SKIP_ASM
/**
 * Re-ranks the riders by the AI's RaceRankType and tells the audio system about each change of place.
 *
 * Does nothing for AI_RR_None or before cAI_isAILoadedAndReady. AI_RR_DistToFinish ranks racers by -(distance left + 20
 * x their current place RaceRanking), so a rider must gain 20 units to pass; AI_RR_TotalPoints ranks by the metrix's
 * +0x198 points. Keys are sorted largest first (SORT_shell). For each new place that differs from RaceRanking,
 * cSSXAudio_ChangePosition gets the rider, the riders after and before it and the old and new place; the place is
 * stored in RaceRanking. Actors get key 0xFFFF in AI_RR_DistToFinish, which sorts them ahead of every racer, but
 * -0xFFFF in AI_RR_TotalPoints. The two branches on mFinishTime >= 10 compute the same key.
 *
 */
void cAI::UpdateRankingPlacement()
{
    cAI* self = this;
    if (self->RaceRankType == AI_RR_None)
        return;
    if (self->isAILoadedAndReady() == 0)
        return;
    int idx[8];
    int keys[8];
    int i;
    for (i = 0; i < self->NumberOfRidersAllocated; i++)
    {
        idx[i] = i;
        cRider* rider = self->Riders[i];
        switch (self->RaceRankType)
        {
        case AI_RR_DistToFinish:
            if (rider->mIsActor)
                keys[i] = 0xFFFF;
            else
            {
                int far = rider->mFinishTime >= 10.0f;
                if (far)
                    keys[i] = -(int)(rider->getDistanceLeft() + (float)(rider->RaceRanking * 20));
                else
                    keys[i] = -(int)(rider->getDistanceLeft() + (float)(rider->RaceRanking * 20));
            }
            break;
        case AI_RR_TotalPoints:
            if (rider->mIsActor)
                keys[i] = -0xFFFF;
            else
                keys[i] = rider->mMetrix->Totals.TotalPoints;
            break;
        }
    }
    PC_HOOK(marathon_rank, self, keys); // PC: a Marathon Race's places by progress along the run (pc/net)
    // Re-read count into a local: GCSE makes this load redundant with the loop-test
    // loads and leaves a copy (a0 = v0) after each of them.
    int n = self->NumberOfRidersAllocated;
    SORT_shell(n, keys, idx);
    int j;
    for (j = 0; j < self->NumberOfRidersAllocated; j++)
    {
        if (self->Riders[idx[j]]->RaceRanking != j)
        {
            cRider* next = 0;
            cRider* prev = 0;
            if (j > 0)
                prev = self->Riders[idx[j - 1]];
            if (j < self->NumberOfRidersAllocated - 1)
                next = self->Riders[idx[j + 1]];
            cAudioInterface_bxAudio()->ChangePosition(self->Riders[idx[j]], next, prev,
                                                      self->Riders[idx[j]]->RaceRanking, j);
        }
        self->Riders[idx[j]]->RaceRanking = j;
    }
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", cAI_ridersOnPath);
#ifdef SKIP_ASM
/**
 * Counts the riders whose AI path (cRider::AIPath, the pointer cRider_getAIPath returns) equals @p value.
 *
 * Goes over the AI's NumberOfRidersAllocated Riders. Nothing in the source calls it.
 *
 * @param value  the path to look for (On Tour cAIPath* path; cComputer_scorePath passes one to the similar
 *               cAI_aiRidersOnPath)
 * @return the number of matching riders
 */
int cAI::ridersOnPath(cAIPath* value)
{
    int count = 0;
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        cRider* rider = Riders[i];
        if (rider->AIPath == value) {
            count++;
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("ai/aigroup", cAI_aiRidersOnPath);
#ifdef SKIP_ASM
/**
 * Counts the computer riders whose AI path (cRider::AIPath, the pointer cRider_getAIPath returns) is @p path.
 *
 * A rider counts when its isComputer virtual (slot 9) returns true. cComputer_scorePath uses it.
 *
 * @param path  the path to look for
 * @return the number of matching computer riders
 */
int cAI::aiRidersOnPath(cAIPath* path)
{
    int n = 0;
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        if (Riders[i]->isComputer())
        {
            if (Riders[i]->AIPath == path)
                n++;
        }
    }
    return n;
}
#endif
