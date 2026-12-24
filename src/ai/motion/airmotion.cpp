#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "be/beintnewrace.h"
#include "world/patchrecord.h"
#include "intersect/worldrider.h"
#include "util/surfprop.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "ai/rideranim.h"
#include "replay/playbackman.h"
#include "replay/frameptr.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/player.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "intersect/worldline.h"
#include "units.h"
#include "be/be.h"
#include "be/beintstat.h"
#include "intersect/overlaplist.h"
#include "wscript/wscriptman.h"
#include "ai/motion/airmotion.h"
#include "ai/rider.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_gainFocus);
#ifdef SKIP_ASM
/**
 * Starts the air motion: launches the air predictor from the rider's current position and velocity.
 *
 * IsLandVelAlign is set when the motion being left is MS_Handplant (5); cAirMotion_step() then also lines the
 * rider's heading up with the predicted landing velocity. The predictor's terminal speed is 3333.33.
 *
 * @param state  the motion state being left (eMotionState; On Tour prev)
 */
void cAirMotion::gainFocus(int state)
{
    IsLandVelAlign = state == MS_Handplant;
    cRider* rider = this;
    rider->mAirPredictor->startLaunchIntoAir(rider->mPosition, rider->mVelocity, kph2cps(120.0f));
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_loseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing when the air motion loses focus; the body is empty.
 */
void cAirMotion::loseFocus()
{
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_step);
#ifdef SKIP_ASM
/**
 * Moves the rider one frame along the air predictor's path and turns it to meet the predicted landing.
 *
 * Applies wind (cRider_updateWind), steps position and velocity with cAirPredictor_updateFlightPath() by mTimeScale / 60, sets
 * mGroundNormal to the rider's posed up vector (RiderRoot row 2) and GroundVelocity to zero. When the
 * predictor has a landing (kSS_SimDone or kSS_SimCheckObjectsDone) on a triangle with flag 0x8, on a surface that is
 * neither eST_Rock_WipeOut
 * nor a reset surface (+0x44), it turns the rider's up toward the landing normal, paced to finish around
 * touchdown (rate = time scale / time to landing, at most 80 degrees/s). In CS_Spin with |AirAdjSpin| above 5
 * degrees only the up axis turns; otherwise the heading also follows the landing velocity (flipped to the
 * rider's front) when the landing is steep (normal z < 0.3) or IsLandVelAlign is set.
 */
void cAirMotion::step()
{
    updateWind();
    cRider* rider = this;
    rider->mAirPredictor->updateFlightPath(rider->mTimeScale * (1.0f / 60.0f), rider->mPosition, rider->mVelocity);
    cRider* rider1 = this;
    {
        t4Vector up = rider1->RiderRoot.row[2];
        rider1->mGroundNormal = up;
    }
    GroundVelocity = t4vect_Zero;
    int st = mAirPredictor->SimState;
    int ok = 0;
    if (st == cAirPredictor::kSS_SimDone || st == cAirPredictor::kSS_SimCheckObjectsDone) ok = 1;
    if (ok) {
        cRider* rider2 = this;
        cAirPredictor* ap = rider2->mAirPredictor;
        int idx = ap->GuessLandSurface;
        tSurfData* snow = &SSXApp->Game->SurfPropCache->SurfData[idx];
        int flag = 0;
        short sf = ap->SurfaceFlags;
        if (sf != cAirPredictor::kNoSurfaceFlags) {
            int orientableBit = sf & 8;
            flag = orientableBit != 0;
        }
        if (idx != eST_Rock_WipeOut && snow->IsResetSurface == 0 && flag) {
            float timeLeft = ap->TotalAirTime - ap->CurAirTime;
            float timeScale = rider2->mTimeScale;
            float x;
            if (timeLeft >= 1.0f / 60.0f)
                x = timeScale / timeLeft;
            else
                x = timeScale * 59.999996f;
            float y = mTimeScale * deg2rad(80.0f);
            if (static_cast<cRider*>(this)->getControlState() == CS_Spin) {
                cRider* rider3 = this;
                int big = 1;
                if (!(deg2rad(5.0f) < AbsF(rider3->mRiderHandler->AirAdjSpin))) big = 0;
                if (big) {
                    rider3->alignRiderAxis(rider3->mAirPredictor->GuessLandNormal, t4vect_Zero, x, y);
                    goto done;
                }
            }
            cRider* rider4 = this;
            cAirPredictor* ap4 = rider4->mAirPredictor;
            char* tgt = (char*)&ap4->GuessLandNormal;
            if (ap4->GuessLandNormal.z < 0.3f || IsLandVelAlign != 0) {
                t4Vector frontAlign = ap4->GuessLandVelocity;
                if (Vec4DotSecondByValue(frontAlign, rider4->mMatrix.row[1]) < 0.0f) {
                    Vec4ScaleInPlaceSplitNoClobber(frontAlign, -1.0f);
                }
                cRider* rider5 = this;
                rider5->alignRiderAxis(rider5->mAirPredictor->GuessLandNormal, frontAlign, x, y);
            } else {
                rider4->alignRiderAxis(*(const t4Vector*)tgt, t4vect_Zero, x, y);
            }
        }
    }
done:
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_resolve);
#ifdef SKIP_ASM
extern void* cWScriptMan_TheWScriptMan;
extern "C" int tEventFlags_isSet1_i(void* self, int bit) __asm__("tEventFlags_isSet1");
extern "C" void cAirMotion_chooseFakieLandAnim(cAirMotion* self, float v);
extern "C" void cAirMotion_chooseLandAnim(cAirMotion* self, float v);
extern "C" bool cAirMotion_checkTerrainCollisions(cAirMotion* self, t4Vector* out);
void cAirPredictor_land_9C88(void* ap, void* pos, void* vel) __asm__("cAirPredictor_land__FPv");

static inline float clamp_139C88(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}

// Row k of the rider's transform (side, front, up), by value.
static inline t4Vector row_139C88(cRider* r, int k)
{
    return r->mMatrix.row[k];
}


/**
 * Resolves the air motion: lands or crashes the rider when the board meets a surface, then checks collisions.
 *
 * A touchdown needs a board probe hit (cAirMotion_intersectBoard) at fraction >= 0.5 with the velocity
 * relative to the surface heading into it; CS_Spin then drops to CS_Void. Reset surfaces (IsResetSurface) and
 * patches with surface flag 0x2 force an auto reset. Otherwise the rider is pushed out, its ground frame and
 * contact data come from the hit, the inward velocity is cancelled times the surface's LandingHardness (the rest
 * capped at MaxLandingPenetrationVel) and the hit object's node gets the impulse (applyForce). A crash
 * (cRider_flagEventWipeout) follows a layer-2 animation of category kANCAT_Grab to kANCAT_UberGrind whose sequence
 * flags say so
 * (probably an unfinished trick), an upside-down board, or too much fore/aft tilt for a stat-scaled limit;
 * otherwise cRider_flagEventLand() takes the landing, the motion becomes MS_Ground, and the control state and
 * landing animation follow the press type and current control. Terrain (cAirMotion_checkTerrainCollisions),
 * cRider_checkObjectCollisions() and opponents are checked every frame.
 */
void cAirMotion::resolve()
{
    tIntersectInfo hit;
    float intParam = intersectBoard(hit);
    float vn = 0.0f;
    if (intParam >= 0.5f) {
        vn = Vec4Dot(Vec4Sub(mVelocity, hit.Ivel), hit.Inorm);
    }
    if (intParam >= 0.5f && vn < 0.0f) {
        float spd = Vec4Length(mVelocity);
        PC_HOOK(track_rider_touchdown, static_cast<cRider*>(this), &hit);  // PC: Tricky's Cracked panes (pc/tracks)
        if (static_cast<cRider*>(this)->getControlState() == CS_Spin) {
            setControlState(CS_Void);
        }
        cAirPredictor_land_9C88(mAirPredictor, &mPosition, &mVelocity);
        tSurfData* surf = &SSXApp->Game->SurfPropCache->SurfData[hit.Stype];
        int fl;
        if (surf->IsResetSurface != 0 || (hit.Patch != 0 && (fl = (short)hit.Patch->m_sSurfaceFlags, (fl & 2) != 0))) {
            checkForReset(0, eAR_ResetSurface);
            return;
        }
        float pen = Vec4Dot(Vec4Sub(hit.Ipos, mPosition),
                hit.Inorm) - surf->PowderDepth3G;
        if (0.0f < pen) {
            t4Vector push = Vec4Scale(hit.Inorm, pen);
            moveFromCollision(push);
        }
        mGroundNormal = hit.Inorm;
        GroundVelocity = hit.Ivel;
        LastLandSpeed = -vn;
        LastGroundNormal = mGroundNormal;
        if (hit.Patch != 0) {
            mGroundPolyId = hit.Patch->m_RID;
            PatchUV.x = hit.u;
            PatchUV.y = hit.v;
        } else {
            mGroundPolyId = 0xFFFFFFFF;
        }
        t4Vector imp = Vec4Scale(mGroundNormal, -vn);
        Vec4ScaleInPlaceSplit(imp, surf->LandingHardness);
        Vec4AddInPlaceSplit(mVelocity, imp);
        cRider* rider = this;
        float vn2 = -Vec4Dot(rider->mVelocity, rider->mGroundNormal);
        if (surf->MaxLandingPenetrationVel < vn2) {
            Vec4AddInPlaceSplit(mVelocity, Vec4Scale(rider->mGroundNormal,
                    vn2 - surf->MaxLandingPenetrationVel));
        }
        if (hit.Inst != 0) {
            cInstanceNode* handler = hit.Inst->m_pActiveNode;
            if (handler != 0) {
                handler->applyForce(hit, Vec4Scale(Vec4Scale(imp, -1.0f), (float)SSXApp->TimerHz));
            }
        }
        int anim = kAID_Invalid;
        cRider* landedRider = this;
        landedRider->mGroundForward = Vec4Normalize(Vec4Sub(
            row_139C88(landedRider, 1),
            Vec4Scale(landedRider->mGroundNormal,
                      Vec4Dot(row_139C88(landedRider, 1), landedRider->mGroundNormal))));
        mGroundSide = Vec3Cross(mGroundNormal, mGroundForward);
        mSurfaceType = hit.Stype;
        mGroundContactPoint = hit.Ipos;
        SnowOffset = Vec4Dot(Vec4Sub(mPosition, hit.Ipos),
                mGroundNormal);
        if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Uber) {
            if (!mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(2)) anim = 361;
        } else if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_UberGrind) {
            if (!mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(3)) anim = 361;
        } else {
            int flip = 0;
            if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Tweak) {
                flip = tEventFlags_isSet1_i(&mRiderAnim->getCurrentAnimSequence(2)->Events,
                        2) == 0;
            } else if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Grab &&
                       !mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(2)) {
                flip = tEventFlags_isSet1_i(&mRiderAnim->getCurrentAnimSequence(2)->Events,
                        0) != 0;
            }
            cRider* rider = this;
            if (Vec4Dot(row_139C88(rider, 2), rider->mGroundNormal) < 0.0f) {
                flip = 1;
            }
            if (flip) {
                float sideDot = Vec4Dot(row_139C88(rider, 0), rider->mGroundNormal);
                float frontDot = Vec4Dot(row_139C88(rider, 1), rider->mGroundNormal);
                float upDot = Vec4Dot(row_139C88(rider, 2), rider->mGroundNormal);
                if (AbsF(frontDot) > AbsF(sideDot) && AbsF(frontDot) > AbsF(upDot)) {
                    anim = frontDot < 0.0f ? 354 : 355;
                } else if (AbsF(upDot) > AbsF(sideDot) && AbsF(upDot) > AbsF(frontDot)) {
                    if (upDot < 0.0f) {
                        anim = 350;
                    } else {
                        int k;
                        if (Vec4Length(mVelocity) > kph2cps(80.0f)) {
                            anim = 352;
                            k = (int)AIrand() & 3;
                        } else {
                            anim = 352;
                            k = (int)AIrand() & 1;
                        }
                        if (k != 0) {
                            anim = k == 1 ? 353 : 351;
                        }
                    }
                } else {
                    anim = sideDot < 0.0f ? 357 : 356;
                }
            } else if (rider->PressMode == 0) {
                float tiltDot = Vec4Dot(row_139C88(rider, 2), rider->mGroundForward);
                float k = ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getLandingAttrib(mAIIndex,
                        mStatsIndex) * 0.299991f + 1.0f;
                if (k * 0.6999623f < tiltDot) {
                    anim = 348;
                } else if (tiltDot < k * -0.6999623f) {
                    anim = 349;
                }
            }
        }
        if (anim != kAID_Invalid) {
            tCollideInfo info;
            info.Pos = hit.Ipos;
            info.Direct = Vec4Normalize(mVelocity);
            info.Reflect = hit.Inorm;
            info.Vel = AbsF(vn);
            flagEventWipeout(anim, 0, mSurfaceType, &info);
        } else {
            cRider* rider5 = (cRider*)(((char*)static_cast<cRider*>(this)));
            rider5->flagEventLand(rider5->mGroundNormal.z < 0.7f, 0, rider5->PressMode, &hit, spd);
            setMotionState(0);
            if (static_cast<cRider*>(this)->getControlState() != CS_UberGrind) {
                if (static_cast<cRider*>(this)->getControlState() == CS_Prewind) {
                    undoRailslideModeOrientation();
                    if (vn < -kph2cps(50.0f)) {
                        chooseLandAnim(vn);
                    }
                } else if (PressMode != 0) {
                    if (static_cast<cRider*>(this)->getControlState() != CS_BoardPress) {
                        if (PressMode == kPM_Nose) {
                            mRiderAnim->play(kAID_NoseLand, false, -1.0f);
                        } else {
                            mRiderAnim->play(kAID_TailLand, false, -1.0f);
                        }
                        setControlState(CS_BoardPress);
                    }
                } else {
                    undoRailslideModeOrientation();
                    setControlState(0);
                    if (cRider_isChangeFakieGround(((char*)static_cast<cRider*>(this)))) {
                        chooseFakieLandAnim(vn);
                    } else {
                        chooseLandAnim(vn);
                    }
                }
            }
            cRider* rider = this;
            float k = clamp_139C88(
                AbsF(Vec4Dot(row_139C88(rider, 1), Vec4Normalize(rider->mVelocity))), 1.0f, 1.0f);
            Vec4ScaleInPlaceSplit(mVelocity, k);
            ((cWScriptMan*)cWScriptMan_TheWScriptMan)->eventLand();
        }
    }
    cRider_updateBoundBox((cRider*)((char*)static_cast<cRider*>(this)), 0);
    t4Vector out;
    mSphereTree->sphMask = kInAirSphereMask;
    int got = checkTerrainCollisions(out);
    mSphereTree->sphMask = 0xFFFFFFFF;
    if (got) {
        cRider_checkObjectCollisions((cRider*)((char*)static_cast<cRider*>(this)), &out);
    } else {
        cRider_checkObjectCollisions((cRider*)((char*)static_cast<cRider*>(this)), 0);
    }
    checkOpponentCollisions();
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_intersectBoard);
#ifdef SKIP_ASM
/**
 * Probes for a surface along the rider's up axis through the board, filling a hit record.
 *
 * Casts a capsule (radius 0.575) from 200 units below to 200 units above the board-root bone (mBoneBoardRoot)
 * along the rider's posed up vector (RiderRoot row 2) against its overlap list with the line hint (mLineHint). A
 * hit whose instance has an active node (m_pActiveNode) is reported to it (updateIntersectInfo).
 *
 * @param hit  hit record to fill (position, normal, velocity, surface type, objects)
 * @return the hit's fraction along the probe (0.5 is the bone, so >= 0.5 means the surface is at or above
 *         it), or a negative value when nothing was hit
 */
float cAirMotion::intersectBoard(tIntersectInfo& hit)
{
    cRider* rider = this;
    t4Vector* pt = (t4Vector*)&rider->mAnimModel->bones[rider->mBoneBoardRoot];
    t4Vector dir = rider->RiderRoot.row[2];
    cWorldLine seg(Vec4SubNoClobber(*pt, Vec4ScaleNoClobber(dir, 200.0f)),
                   Vec4AddNoClobber(*pt, Vec4ScaleNoClobber(dir, 200.0f)),
                   0.575f, kIntPrecision_High);
    cRider* rider2 = this;
    float hitParam = rider2->mOverlapList->terrainIntersect1(seg, hit, rider2->mLineHint);
    if (hitParam >= 0.0f)
    {
        tInstanceRecord* hitObject = hit.Inst;
        if (hitObject)
        {
            cInstanceNode* handler = hitObject->m_pActiveNode;
            if (handler)
            {
                handler->updateIntersectInfo(hit);
            }
        }
    }
    return hitParam;
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_chooseFakieLandAnim);
#ifdef SKIP_ASM
/**
 * Plays the landing animation for a fakie landing, hard or soft by the landing speed.
 *
 * Below -2222.22 it plays anim 0x41 and clears the rider's mSpinRate; otherwise it plays anim 0x40.
 *
 * @param normSpeed  landing velocity along the ground normal, negative into the ground (On Tour normSpeed)
 */
void cAirMotion::chooseFakieLandAnim(float normSpeed)
{
    if (normSpeed < -kph2cps(80.0f))
    {
        mRiderAnim->play(65, false, -1.0f);
        mSpinRate = 0.0f;
    }
    else
    {
        mRiderAnim->play(0x40, false, -1.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_chooseLandAnim);
#ifdef SKIP_ASM
/**
 * Plays the landing animation for a regular (not fakie) landing from the landing speed and any spin-out.
 *
 * Below -2222.22 it plays anim 0x3F and clears mSpinRate. Otherwise a spin-out (|mSpinRate| > pi) picks 0x42
 * or 0x43 by its sign, else 0x3E below -1250 and 0x3D for a soft landing.
 *
 * @param normSpeed  landing velocity along the ground normal, negative into the ground (On Tour normSpeed)
 */
void cAirMotion::chooseLandAnim(float normSpeed)
{
    if (normSpeed < -kph2cps(80.0f))
    {
        mRiderAnim->play(0x3F, false, -1.0f);
        mSpinRate = 0.0f;
    }
    else
    {
        cRider* rider = this;
        float pi = deg2rad(180.0f);
        float spinRate = rider->mSpinRate;
        if (spinRate < -pi)
            rider->mRiderAnim->play(66, false, -1.0f);
        else if (spinRate > pi)
            rider->mRiderAnim->play(67, false, -1.0f);
        else if (normSpeed < -1250.0f)
            rider->mRiderAnim->play(0x3E, false, -1.0f);
        else
            rider->mRiderAnim->play(61, false, -1.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_checkTerrainCollisions);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


// The rider's posed up vector (RiderRoot row 2), by value: retail stores the returned copy before copying it on.
static inline t4Vector riderUp_AA48(cRider* r)
{
    return r->RiderRoot.row[2];
}

/**
 * Pushes the airborne rider out of terrain and deflects its velocity off the surface.
 *
 * Skipped in CS_Reset. A world query (a cWorldRider local) built from the rider's sphere tree runs with its
 * posed up vector (RiderRoot row 2) as its reject normal against the overlap list with the wall hint (mWallHint).
 * On a hit the rider moves out by 1.1 times the depth; if it is moving into the surface, the inward velocity is
 * removed plus a bounce of max(5% of it, 27.78) and the impact goes to cRider_reactToCollision() (rumble, possible
 * crash or reset). The query is destroyed when it goes out of scope.
 *
 * @param outp  receives the surface normal when the function returns 1
 * @return true when the rider hit terrain while moving into it (false also when it was only pushed out)
 */
bool cAirMotion::checkTerrainCollisions(t4Vector& outp)
{
    if (static_cast<cRider*>(this)->getControlState() == CS_Reset)
        return false;
    tIntersectInfo hit;
    cRider* rider = this;
    cWorldRider sph(rider->mSphereTree, !rider->isHuman());
    sph.rejectNormal = riderUp_AA48(static_cast<cRider*>(this));
    sph.useRejectNormal = 1;
    float penetration = mOverlapList->terrainIntersect1(sph, hit, mWallHint);
    if (penetration < 0.0f)
        return false;
    {
        t4Vector push = Vec4Scale(Vec4Scale(hit.Inorm, 1.1f), penetration);
        moveFromCollision(push);
        float dot2 = Vec4Dot(Vec4Scale(hit.Inorm, -1.0f), mVelocity);
        if (dot2 < 0.0f)
            return false;
        t4Vector n = Vec4Normalize(mVelocity);
        float k = dot2 * 0.05f < kph2cps(1.0f) ? kph2cps(1.0f) : dot2 * 0.05f;
        Vec4AddInPlaceNoClobber(mVelocity, Vec4Scale(hit.Inorm, dot2 + k));
        updateOrientationImplicit();
        tCollideInfo info;
        info.Pos = hit.Ipos;
        info.Direct = n;
        info.Reflect = hit.Inorm;
        info.Vel = dot2;
        reactToCollision(&info, hit.Stype);
        outp = hit.Inorm;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the air-motion state (its first 4 bytes, IsLandVelAlign) to a replay frame.
 *
 * Calls the stream's write virtual (slot 1) with this object and the size 4.
 *
 * @param obj  replay stream to write to (On Tour cReplayFramePtr*)
 */
void cAirMotion::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cAirMotionState*>(this), 0x4);
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the air-motion state (its first 4 bytes, IsLandVelAlign) back from a replay frame.
 *
 * Calls the stream's read virtual (slot 2) with this object and the size 4.
 *
 * @param obj  replay stream to read from (On Tour cReplayFramePtr*)
 */
void cAirMotion::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cAirMotionState*>(this), 0x4);
}
#endif
