#include "vtable.h"
#include "common.h"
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
#include "path/basepath.h"
#include "path/trackpath.h"
#include "visualfx/splashfx.h"
#include "path/pathsys.h"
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
#include "ealib/mem.h"

#ifdef SKIP_ASM
extern "C" float cRider_calculateAheadDist(cRider* self, int arg1);
extern "C" float cPath_intersectPath(void* path, void* a1, void* a2, void* a3, int n);
#endif

//100%
INCLUDE_ASM("ai/riderpath", cRider_initPath);
#ifdef SKIP_ASM
extern "C" void* cPathSys_getStartpoint(void*, int, int);


extern "C" float cPath_intersectPath1(void* path, void* a1, void* a2, void* a3, void* hint, int n);

/**
 * Attaches the rider to its start point's track and AI paths, optionally placing it at the start gate first.
 *
 * Gets start point mAIIndex of type 1 from gPaths (cPathSys_getStartpoint, On Tour cPathSys::getStartpoint). With @p flag the
 * rider is put at the start position moved along the start direction by cRider_getStartGateHorizOffset (On Tour
 * getStartGateHorizOffset), facing that direction, with AI anim 5 (cRider_putAt, putAt).
 *
 * Then the path hints (mAIPathHint, mTrackPathHint) are reset (NodeID = -1), the start point's InitTrackPath and
 * InitAIPath are stored in TrackPath / AIPath, the distance to the finish (mDistToFinish and MinDistanceLeft) is the
 * track length (+0x38) minus the rider's position on the track path (0 if past the end), the AI path position goes to
 * PrevPathParam / PathParam, and IntersectPos is the AI path point 796 units ahead.
 *
 * @param flag  On Tour resetPosition: also move the rider to the start gate
 */
void cRider::initPath(bool flag)
{
    tPathStartpoint* startPoint = (tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, mAIIndex);
    PC_HOOK(freeroam_spawn, this, &startPoint); // PC: a multi-rider free ride's start row (pc/net/freeride.cpp)
    if (flag)
    {
        t4Vector dir;
        t4Vector pos;
        dir.x = startPoint->Dir.x;
        dir.y = startPoint->Dir.y;
        dir.z = startPoint->Dir.z;
        dir.w = 0.0f;
        pos.x = startPoint->Pos.x;
        pos.y = startPoint->Pos.y;
        pos.z = startPoint->Pos.z;
        pos.w = 1.0f;
        Vec4AddInPlaceSplitByValueNoReorder(pos, Vec4ScaleNoClobber(dir, getStartGateHorizOffset()));
        putAt(pos, (const float*)&dir, 0.0f, 5);
        PC_HOOK(track_start, this, &pos, &dir);
    }
    mAIPathHint->NodeID = -1;
    mTrackPathHint->NodeID = -1;
    TrackPath = startPoint->InitTrackPath;
    AIPath = startPoint->InitAIPath;
    t4Vector up;
    up.x = 0.0f;
    up.y = 0.0f;
    up.z = 0.0f;
    up.w = 1.0f;
    float out;
    float res = cPath_intersectPath1(TrackPath, &mPosition, &up, &out, mTrackPathHint, 1);
    float trackLen = TrackPath->BaseDistanceLeft;
    if (trackLen < res)
        res = 0.0f;
    mDistToFinish = MinDistanceLeft = trackLen - res;
    PC_HOOK(track_path_init, this); // PC: an imported track's laps (pc/tracks)
    res = cPath_intersectPath1(AIPath, &mPosition, &PathPos, &PathDistXY, mAIPathHint, 1);
    PrevPathParam = PathParam = res;
    t4Vector pos2 = AIPath->getPathPos(0, res + 796.0f);
    *(&IntersectPos) = pos2;
}
#endif

//100%
INCLUDE_ASM("ai/riderpath", cRider_updateTrackPath);
#ifdef SKIP_ASM
extern tPathEventNode cRider_updateTrackPath_pathEventsPrev[];
extern "C" void cRider_checkTrackPathEvents(cRider* self, float* a, float* b, t4Vector* c);
extern "C" void cRider_checkTrackPathSwitch(cRider* self, bool a);


/**
 * Tracks the rider along its track path: switches path when needed and raises the path events it enters and leaves.
 *
 * Copies the rider's current event list (PathEventsCur, NumPathEventsCur entries) to
 * cRider_updateTrackPath_pathEventsPrev, then cRider_checkTrackPathEvents (On Tour checkTrackPathEvents) gives the
 * distance from the path, the path position and point. While the rider has distance left (MinDistanceLeft > 0) it
 * calls cRider_checkTrackPathSwitch (On Tour checkTrackPathSwitch) with 0 when more than 500 off the path (only
 * every 60th AITick), with 1 within 200 of the path's end, or with 0 when the path's vtable slot 2 says to; a path
 * change resets mTrackPathHint and re-measures.
 *
 * Each event in the new list is reported with cRider_flagEventPathEvent as current, flagged as previous too
 * when it was in the old list; old events no longer present are reported as previous only.
 */
void cRider::updateTrackPath()
{
    MEM_copy(cRider_updateTrackPath_pathEventsPrev, PathEventsCur, NumPathEventsCur << 4);
    int n = NumPathEventsCur;
    t4Vector pathPos;
    float pathDistXY;
    float pathParam;
    checkTrackPathEvents(pathDistXY, pathParam, pathPos);
    if (0.0f < MinDistanceLeft)
    {
        void* old = TrackPath;
        if (500.0f < pathDistXY && SSXApp->Game->AI->AITick % 60 == 0)
            this->checkTrackPathSwitch(false);
        else if (TrackPath->getLength() - 200.0f < pathParam)
            this->checkTrackPathSwitch(true);
        else
        {
            cTrackPath* trackPath = TrackPath;
            if (trackPath->isForkInPath(MinDistanceLeft, mDistToFinish))
                this->checkTrackPathSwitch(false);
        }
        if ((void*)TrackPath != old)
        {
            mTrackPathHint->NodeID = -1;
            checkTrackPathEvents(pathDistXY, pathParam, pathPos);
        }
    }
    int i;
    for (i = 0; i < NumPathEventsCur; i++)
    {
        int j;
        for (j = 0; j < n; j++)
        {
            if (PathEventsCur[i].Type == cRider_updateTrackPath_pathEventsPrev[j].Type
                && PathEventsCur[i].Arg == cRider_updateTrackPath_pathEventsPrev[j].Arg)
            {
                cRider_updateTrackPath_pathEventsPrev[j].Type = 0;
                break;
            }
        }
        flagEventPathEvent(&PathEventsCur[i], j < n, true);
    }
    for (i = 0; i < n; i++)
    {
        if (cRider_updateTrackPath_pathEventsPrev[i].Type)
            flagEventPathEvent(&cRider_updateTrackPath_pathEventsPrev[i], true, false);
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderpath", cRider_calculateAheadDist);
#ifdef SKIP_ASM
/**
 * Returns how far ahead along the path the rider aims: the normal look-ahead or a short one.
 *
 * @param useNormalDistance  On Tour UseNormalDistance: use the normal look-ahead distance
 * @return 796.0 when @p useNormalDistance is set, else 200.0
 */
float cRider::calculateAheadDist(int useNormalDistance)
{
    float aheadDist = 796.0f;
    if (useNormalDistance == 0) {
        aheadDist = 200.0f;
    }
    return aheadDist;
}
#endif

// R5900 128-bit GPR quadword, for functions that copy/return a 16-byte
// block via a single lq/sq pair instead of word-by-word.
typedef int cQuad128 __attribute__((mode(TI)));

//100%
INCLUDE_ASM("ai/riderpath", cRider_setAimTarget);
#ifdef SKIP_ASM
/**
 * Makes the path look-ahead point the rider's aim target.
 *
 * Copies the 16-byte vector at +0x4A0 (the look-ahead point cRider_initPath and the path updates set) to +0x4B0. On
 * Tour's version takes a UseNormalDistance bool it never reads; retail's has no argument.
 *
 * @return the copied vector (an artefact of the C; the caller ignores it)
 */
extern "C" cQuad128 cRider_setAimTarget(cRider* self)
{
    cQuad128 aimPoint = *(cQuad128*)&self->IntersectPos;
    *(cQuad128*)&self->AimTargetPos = aimPoint;
    return aimPoint;
}
#endif

//100%
INCLUDE_ASM("ai/riderpath", cRider_isPipeJump__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the rider is doing a pipe jump; a stub that always says no.
 *
 * @return always 0
 */
int cRider::isPipeJump()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("ai/riderpath", cRider_updateAIPath);
#ifdef SKIP_ASM
// PORT: the unit defines cRider_isPipeJump as int; here its result is used as a bool (xori 1).
bool cRider_isPipeJump_b(void* self) __asm__("cRider_isPipeJump__FPv");
// PORT: the unit defines cRider_setAimTarget(void* self); callers pass a second arg in $5.
cQuad128 cRider_setAimTarget_2(void* self, int a) __asm__("cRider_setAimTarget");
extern "C" void cRider_checkAIPathSwitch(cRider* self, bool a);

static inline float atan2_001125C0(float y, float x)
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

/**
 * Follows the rider along its AI path: position on it, look-ahead aim point, path switching and the heading to aim for.
 *
 * Keeps the previous path position (+0x4C0 = +0x4C4), then intersects the rider's position (+0x110) with the AI path
 * (+0xAB8): cPath_intersectPath1 with mAIPathHint normally, or the hint-less cPath_intersectPath for a pipe jump (cRider_isPipeJump__FPv,
 * which always says no). The closest point goes to +0x490 and the distance off the path to +0x4C8. The aim point +0x4A0
 * is the path point cRider_calculateAheadDist further on, and cRider_setAimTarget copies it to the
 * aim target.
 *
 * While the rider still has distance left (+0x4D4 > 0) it calls cRider_checkAIPathSwitch with 0 when more than
 * 500 off the path (only every 60th AITick), with 1 within 200 of the path's end, or with 0 when the path's vtable slot
 * 2 says so. Finally +0x4CC = atan2 of the aim point minus the closest point (x/y).
 */
void cRider::updateAIPath()
{
    PrevPathParam = PathParam;
    int nf = !cRider_isPipeJump_b((char*)this);
    if (nf)
        PathParam = cPath_intersectPath1(AIPath, &mPosition, &PathPos, &PathDistXY, mAIPathHint, nf);
    else
        PathParam = cPath_intersectPath(AIPath, &mPosition, &PathPos, &PathDistXY, 0);
    float k = calculateAheadDist(nf);
    *(&IntersectPos) = AIPath->getPathPos(0, PathParam + k);
    cRider_setAimTarget_2(((char*)this), nf);
    if (0.0f < MinDistanceLeft)
    {
        if (500.0f < PathDistXY && SSXApp->Game->AI->AITick % 60 == 0)
            checkAIPathSwitch(false);
        else if (AIPath->getLength() - 200.0f < PathParam)
            checkAIPathSwitch(true);
        else
        {
            cAIPath* aiPath = AIPath;
            if (aiPath->isForkInPath(PrevPathParam, PathParam))
                checkAIPathSwitch(false);
        }
    }
    float dx = IntersectPos.x - PathPos.x;
    float dy = IntersectPos.y - PathPos.y;
    PathHeading = atan2_001125C0(dy, dx);
}
#endif

//100%
INCLUDE_ASM("ai/riderpath", cRider_checkTrackPathSwitch);
#ifdef SKIP_ASM
/**
 * Picks the best track path near the rider, optionally ignoring the current one.
 *
 * The probe point is the rider's position (+0x110) moved along its velocity (mVelocity) by the normal look-ahead
 * (cRider_calculateAheadDist(self, 1)), or the position itself when standing still. Up to 3 nearby track paths come from
 * cPathSys_getNearTrackPaths (On Tour cPathSys::getNearTrackPaths). Each (except the current one when @p skipCur) is scored by the
 * squared distance from the rider to its nearest point plus that from the probe to the point 796 further along; the
 * lowest wins and becomes the track path (+0xAB4).
 *
 * For the current path, a position more than 1592 away from the expected distance-to-finish (+0x4D0) resets
 * mTrackPathHint.
 *
 * @param skipCur  On Tour mustSwitch: never keep the current track path
 */
void cRider::checkTrackPathSwitch(bool skipCur)
{
    cTrackPath* paths[3];
    t4Vector out;
    t4Vector pos;
    float len = Vec4Length(*(&mVelocity));
    void* best = TrackPath;
    float bestD = 1.0e37f;
    if (len == 0.0f) {
        pos = *(&mPosition);
    } else {
        float aheadScale = calculateAheadDist(1) / len;
        pos = Vec4AddNoClobber(*(&mPosition), Vec4ScaleNoClobber(*(&mVelocity), aheadScale));
    }
    int n = ((cPathSys*)gPaths)->getNearTrackPaths((float*)&pos, paths, 3);
    for (int i = 0; i < n; i++) {
        if (skipCur && paths[i] == (void*)TrackPath) {
            continue;
        }
        float tOut;
        float nearParam = cPath_intersectPath(paths[i], &pos, &out, &tOut, 1);
        if (paths[i] == (void*)TrackPath) {
            if (1592.0f < __builtin_fabsf(paths[i]->BaseDistanceLeft - mDistToFinish - nearParam)) {
                mTrackPathHint->NodeID = -1;
            }
        }
        nearParam += 796.0f;
        t4Vector aheadDelta = Vec4SubNoClobber(pos, paths[i]->getPathPos(0, nearParam));
        t4Vector nearDelta = Vec4SubNoClobber(*(&mPosition), out);
        float dist = Vec4Dot(nearDelta, nearDelta) + Vec4Dot(aheadDelta, aheadDelta);
        if (dist < bestD) {
            best = paths[i];
            bestD = dist;
        }
    }
    TrackPath = (cTrackPath*)best;
}
#endif

//100%
INCLUDE_ASM("ai/riderpath", cRider_checkAIPathSwitch);
#ifdef SKIP_ASM
/**
 * Picks a better AI path near the rider and moves the rider onto it.
 *
 * The probe point is the rider's position moved 796 along its velocity (or the position when still). Up to 6 nearby AI
 * paths come from cPathSys_getNearAIPaths (On Tour cPathSys::getNearAIPaths); a path is skipped when it is the current
 * one and @p keep is set, or when the rider is within 200 of its end. A rider whose vtable slot 9 (isComputer) returns
 * true picks the path with the highest slot-20 score (cComputer_scorePath; cPlayer_scorePath returns 0), others the one
 * whose near and look-ahead points are closest. A winner equal to the current path counts as no change.
 *
 * On a change: the AI path (+0xAB8) is replaced, mAIPathHint reset, and the path position (+0x4C4 and +0x4C0), closest
 * point (+0x490), distance off the path (+0x4C8) and aim point (+0x4A0, 796 ahead) are recomputed.
 *
 * @param keep  On Tour mustSwitch: do not consider the current AI path
 */
void cRider::checkAIPathSwitch(bool keep)
{
    if (PC_HOOK_HANDLED(track_path_switch, this, keep)) // PC: an imported track's own path switch (pc/tracks)
        return;
    cAIPath* paths[6];
    t4Vector out;
    t4Vector pos;
    float len = Vec4Length(*(&mVelocity));
    cAIPath* best = 0;
    float bestD = 1.0e37f;
    float bestW = -1.0f;
    if (len == 0.0f) {
        pos = *(&mPosition);
    } else {
        pos = Vec4AddNoClobber(*(&mPosition), Vec4ScaleNoClobber(*(&mVelocity), 796.0f / len));
    }
    int n = ((cPathSys*)gPaths)->getNearAIPaths((float*)&pos, paths, 6, false);
    for (int i = 0; i < n; i++) {
        if (paths[i] == AIPath && keep) {
            continue;
        }
        float tOut;
        float nearParam = cPath_intersectPath(paths[i], &pos, &out, &tOut, 1);
        if (paths[i]->getLength() - 200.0f < nearParam) {
            continue;
        }
        t4Vector aheadDelta = Vec4SubNoClobberVolatile(pos, paths[i]->getPathPos(0, nearParam + 796.0f));
        t4Vector nearDelta = Vec4SubNoClobberVolatile(*(&mPosition), out);
        float dist = Vec4Dot(nearDelta, nearDelta) + Vec4Dot(aheadDelta, aheadDelta);
        if (isComputer() == true) {
            dist = scorePath(paths[i]);
            if (bestW < dist) {
                best = paths[i];
                bestW = dist;
                if (best == AIPath) {
                    best = 0;
                }
            }
        } else {
            if (dist < bestD) {
                best = paths[i];
                bestD = dist;
                if (best == AIPath) {
                    best = 0;
                }
            }
        }
    }
    if (best != 0) {
        AIPath = best;
        mAIPathHint->NodeID = -1;
        float pathParam = cPath_intersectPath1(AIPath, &mPosition, &PathPos, &PathDistXY, mAIPathHint, 1);
        PathParam = pathParam;
        *(&IntersectPos) = AIPath->getPathPos(0, pathParam + 796.0f);
        PrevPathParam = PathParam;
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderpath", cRider_switchToResetPath);
#ifdef SKIP_ASM
/**
 * Moves the rider onto the nearest reset path, ready to be put back on the course.
 *
 * Up to 6 reset paths near the rider (+0x110) come from cPathSys_getNearResetPaths__FPv (On Tour cPathSys::getNearResetPaths). For a
 * non-human rider (cBeing vtable slot 8) a path within 200 of its end is skipped; each candidate is scored by the
 * squared distance to its nearest point plus that to its reset position 796 further on (cAIPath_getResetPos), and the lowest
 * that differs from the current AI path wins.
 *
 * With no AI path at all it returns; otherwise the winner (if any) becomes the AI path, mAIPathHint is reset, the path
 * position (+0x4C4, +0x4C0) re-measured, and the closest point (+0x490) and aim point (+0x4A0, 796 on) are taken from
 * the path's reset positions.
 */
void cRider::switchToResetPath()
{
    if (PC_HOOK_HANDLED(track_reset_path, this)) // PC: an imported track's own reset placement (pc/tracks)
        return;
    void* paths[6];
    t4Vector pos;
    int n = ((cPathSys*)gPaths)->getNearResetPaths(mPosition, paths, 6);
    void* best = 0;
    float bestD = 1.0e37f;
    int i;
    for (i = 0; i < n; i++)
    {
        float tOut;
        float nearParam = cPath_intersectPath(paths[i], &mPosition, &pos, &tOut, 1);
        float len = ((cPath*)paths[i])->getLength();
        if (isHuman() == 0 && len - 200.0f < nearParam)
            continue;
        float aheadParam = nearParam + 796.0f;
        t4Vector aheadDelta = Vec4SubNoClobber(*(&mPosition), cAIPath_getResetPos((cPath*)paths[i], &aheadParam));
        t4Vector nearDelta = Vec4SubNoClobber(*(&mPosition), pos);
        float dist = Vec4Dot(nearDelta, nearDelta) + Vec4Dot(aheadDelta, aheadDelta);
        if (dist < bestD)
        {
            best = paths[i];
            bestD = dist;
            if (best == (void*)AIPath)
                best = 0;
        }
    }
    if (AIPath == 0)
        return;
    if (best)
        AIPath = (cAIPath*)best;
    mAIPathHint->NodeID = -1;
    PathParam = cPath_intersectPath1(AIPath, &mPosition, &PathPos, &PathDistXY, mAIPathHint, 1);
    *(&PathPos) = cAIPath_getResetPos(AIPath, (float*)(&PathParam));
    float aimParam = PathParam + 796.0f;
    *(&IntersectPos) = cAIPath_getResetPos(AIPath, &aimParam);
    PrevPathParam = PathParam;
}
#endif

extern "C" void cRider_flagEventPathCheckpoint(cRider* self, int* checkpoint);

//100%
INCLUDE_ASM("ai/riderpath", cRider_checkTrackPathEvents);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// FAKEMATCH: an extra `dist` read and the `cp` pointer (cp->DistanceLeft re-read) keep jump.c under its duplicate-insn
// limit; plain form 97.81%. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern float cPath_intersectPath1_2FB0(void* track, void* pos, void* iPos, float* iDistXY, tPathIntersectInfo* pi, int is2D) __asm__("cPath_intersectPath1");
extern char gPaths[];

// cTrackPath's vtable entry (g++ 2.95 layout: this-delta, index, fn).

/**
 * Measures the rider's progress on its track path, fires the checkpoints it passed and gathers the events in range.
 *
 * Intersects the rider with the track path (+0xAB4, mTrackPathHint) and sets mDistToFinish = path length (+0x38) - path
 * position. When the rider moved forward (below the previous distance at +0x4D4), every one of gPaths' 6 checkpoints
 * between the old and new distance (the list ends at a zero entry) goes to cRider_flagEventPathCheckpoint, the
 * path's vtable slot 1 collects up to 12 events in the covered range into +0x4DC (count in NumPathEventsCur), and +0x4D4
 * advances. Otherwise the same query runs on the empty range at the old distance.
 *
 * @param vself  the rider (this)
 * @param pathDistXY  receives the rider's distance from the path
 * @param pathParam  receives the rider's position along the path
 * @param pathPos  receives the nearest point on the path
 */
// cRider::checkTrackPathEvents(float& pathDistXY, float& pathParam, t4Vector& pathPos) (On Tour name)
extern "C" void cRider_checkTrackPathEvents(cRider* vself, float* pathDistXY, float* pathParam, t4Vector* pathPos)
{
    cRider* self = (cRider*)vself;
    float trackParam = cPath_intersectPath1_2FB0(self->TrackPath, &self->mPosition, pathPos, pathDistXY, self->mTrackPathHint, 1);
    *pathParam = trackParam;
    cTrackPath* track = self->TrackPath;
    float cur = self->MinDistanceLeft;
    float distLeft = track->BaseDistanceLeft - trackParam;
    PC_HOOK(track_path_dist, self, &distLeft); // PC: an imported track's laps (pc/tracks)
    self->mDistToFinish = distLeft;
    if (distLeft < cur)
    {
        cPathSys* tbl = (cPathSys*)gPaths;
        for (int i = 0; i < 6; i++)
        {
            tPathCheckpoint* cp = &tbl->CheckpointList[i];
            float dist = tbl->CheckpointList[i].DistanceLeft;
            if (dist == 0.0f || dist < self->mDistToFinish)
                break;
            if (cp->DistanceLeft < self->MinDistanceLeft)
                cRider_flagEventPathCheckpoint(self, (int*)cp);
        }
        cTrackPath* curTrack = self->TrackPath;
#if RETAIL_VTABLES
        sVEntry<int(void*, float, float, void*, int)>* vt =
            (sVEntry<int (void*, float, float, void*, int)>*)VPTR_OF(cPath, curTrack);
        self->NumPathEventsCur = vt[1].fn(vthis(curTrack, vt[1]), self->MinDistanceLeft, self->mDistToFinish, (char*)&self->PathEventsCur[0], 0xC);
#else
        self->NumPathEventsCur = curTrack->getEventsInRange(self->MinDistanceLeft, self->mDistToFinish,
                                                            &self->PathEventsCur[0], 0xC);
#endif /* RETAIL_VTABLES */
        self->MinDistanceLeft = self->mDistToFinish;
    }
    else
    {
#if RETAIL_VTABLES
        sVEntry<int(void*, float, float, void*, int)>* vt =
            (sVEntry<int(void*, float, float, void*, int)>*)VPTR_OF(cPath, track);
        self->NumPathEventsCur = vt[1].fn(vthis(track, vt[1]), cur, cur, (char*)&self->PathEventsCur[0], 0xC);
#else
        self->NumPathEventsCur = track->getEventsInRange(cur, cur, &self->PathEventsCur[0], 0xC);
#endif /* RETAIL_VTABLES */
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderpath", cRider_getDistanceLeft__FPv);
#ifdef SKIP_ASM
/**
 * Returns the distance the rider still has to go along the track path.
 *
 * @return mDistToFinish (+0x4D0)
 */
float cRider::getDistanceLeft() const
{
    return mDistToFinish;
}
#endif

//100%
INCLUDE_ASM("ai/riderpath", cRider_getTotalPathDistance__FPv);
#ifdef SKIP_ASM
/**
 * Returns the rider's total path distance, the float at +0x4D8 that cRider_setTotalPathDistance sets.
 *
 * cRider_estimateFinishTick and cRider_estimateFinishScore subtract mDistToFinish from it to get the distance covered.
 *
 * @return the float at +0x4D8
 */
float cRider::getTotalPathDistance() const
{
    return TotalPathDistance;
}
#endif
