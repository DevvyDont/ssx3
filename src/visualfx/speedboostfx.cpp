#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "render/2drender.h"
#include "camera/camera.h"
#include "render/particle.h"
#include "bx/appman.h"
#include "visualfx/snowfall.h"
#include "visualfx/lensfx.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "be/beintnewrace.h"
#include "units.h"
#include "placementnew.h" // cSnowFall's snow boxes, built in place in cMemMan_alloc blocks
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "animation/rideranimbase.h"
#include "visualfx/attachedemitterfx.h"
#include "ai/rideranim.h"
#include "visualfx/splashfx.h"
#include "bx/memory.h"
#include "object/flagnode.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/visualeffectsman.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
extern char* GrMan_boardwakefx __asm__("GrMan");
struct sGs_DAB8 {
    unsigned int f0_0 : 2;
    unsigned int f0_2 : 2;
    unsigned int f0_4 : 28;
    unsigned int f4_0 : 2;
    unsigned int f4_2 : 5;
    unsigned int f4_7 : 5;
    unsigned int f4_12 : 8;
    unsigned int f4_20 : 2;
    unsigned int f4_22 : 1;
    unsigned int f4_23 : 2;
    unsigned int f4_25 : 7;
    unsigned int f8_0 : 5;
    unsigned int f8_5 : 5;
    unsigned int f8_10 : 19;
    unsigned int f8_29 : 3;
    unsigned int wC;
    unsigned int f10 : 16;
    unsigned int f10hi : 16;
    void SetF22(int v) { f4_22 = v; }
};

extern sGs_DAB8 sDrawState_s_defaultDrawState_DAB8 __asm__("sDrawState_s_defaultDrawState");
class cGfx_DAB8 {
public:
    char pad[0xE84];
    sGs_DAB8* stateTop;
    void PushState() { stateTop[1] = stateTop[0]; stateTop++; }
    char padE88[0x10D8 - 0xE88];
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void v66();
    virtual void v67();
    virtual void v68();
    virtual void v69();
    virtual void v70();
    virtual void v71();
    virtual void v72();
    virtual void v73();
    virtual void v74();
    virtual void v75();
    virtual void v76();
    virtual void v77();
    virtual void v78();
    virtual void v79();
    virtual void v80();
    virtual void v81();
    virtual void v82();
    virtual void v83();
    virtual void v84();
    virtual void v85();
    virtual void v86();
    virtual void v87();
    virtual void v88();
    virtual void v89();
    virtual void DrawStrip(void* verts, int tex, int first, int max, int n, float a, float da);
};

static inline float wakeClampE058(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}

void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
// t3Vector with On Tour's t3Vector(float, float, float) constructor.
struct t3VectorInit : t3Vector {
    t3VectorInit(const float& ax, const float& ay, const float& az)
    {
        x = ax;
        y = ay;
        z = az;
    }
};

// t4Vector with On Tour's t4Vector() and t4Vector(float, float, float, float) constructors (the snow and speed boost
// temporaries), and the placement new[] cSnowFall's constructor runs over its camera positions.
struct t4VectorCtor : t4Vector {
    t4VectorCtor() {}
    t4VectorCtor(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
    void* operator new[](unsigned int, void* p) { return p; }
};
#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", cSpeedBoostFX_cSpeedBoostFX);
#ifdef SKIP_ASM
extern "C" void cSpeedBoostFX_reset(cSpeedBoostFX* self);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
inline void* operator new[](unsigned int, void* p) { return p; }

struct sWakePt_6320 {
    char data[0x20];
    sWakePt_6320() {}
};

/**
 * Constructs a rider's speed boost streamers: 30 trail segments and 20 ribbon points, then resets them.
 *
 * In a complete object the cRider virtual base (at +0x3B0) is built first.
 *
 * The points are "cSpeedBoostStreamerFX" (+0x3AC).
 */
cSpeedBoostFX::cSpeedBoostFX()
{
    sWakePt_6320*& pts = (sWakePt_6320*&)mStreamBuf;
    pts = new ("cSpeedBoostStreamerFX", 0, 0) sWakePt_6320[20];
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", _$_13cSpeedBoostFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Destroys a speed boost effect: frees its ribbon points (mStreamBuf) and calls cPS2GraphicsMan_setScreenFade on the graphics manager
 * with 0.
 */
cSpeedBoostFX::~cSpeedBoostFX()
{
    if (mStreamBuf != 0) cMemMan_free(mStreamBuf);
#ifndef HOST
    // The PS2 renderer's screen fade (cPS2GraphicsMan's own, no cGraphicsMan slot); a host renderer has none yet.
    ((cPS2GraphicsMan*)GrMan_boardwakefx)->setScreenFade(0.0f);
#endif /* !HOST */
}

#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", cSpeedBoostFX_reset);
#ifdef SKIP_ASM
/**
 * Resets a speed boost effect; despite the name it reads no replay data (it takes no frame).
 *
 * Sets the colour to red, the ribbon texture to 57 and clears the trail. mMaxStreamerSegments is 20 for a rider with a
 * view (a player) and 18 for others.
 */
void cSpeedBoostFX::reset()
{
    t4Vector defaultSide;
    defaultSide.x = 1.0f;
    defaultSide.y = 0.0f;
    defaultSide.z = 0.0f;
    defaultSide.w = 1.0f;
    mCurrentTexture = 57;
    mAlpha = 0.0f;
    mLastSide = defaultSide;
    mWidth = 0.0f;
    mVOffset = 0.0f;
    mSpeedBoostTrailCurrentLength = 0.0f;
    mSpeedBoostTrailNumSegs = 0;
    mSpeedBoostTrailCurrentSeg = 0;
    mStreamBufLen = 0;
    mStreamBufHead = 0;
    mMaxStreamerSegments = (mViewIndex >= 0) ? 20 : 18;
    mWasInAir = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", cSpeedBoostFX_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
#include "object/being.h"
#include "render/graphicsman.h"






static inline float Clamp_66B8(float v, float lo, float hi)
{
    if (v >= lo) return MinOf(v, hi);
    return lo;
}

static inline float Max_66B8(float a, float b)
{
    return MaxOf(a, b);
}

static inline int Approach_66B8(int x, int target, int step)
{
    if (target + step < x) {
        return x - step;
    }
    if (x < target - step) {
        return x + step;
    }
    return target;
}






static inline t4Vector BonePos_66B8(cRider* o, int bone)
{
    const t4Matrix& boneMatrix = o->mAnimModel->SkelMatrices[bone];
    return boneMatrix.row[3];
}

// The trail width through a reference accessor, as the landed code had it (the update's register allocation follows
// the accessor form; plain member access allocates the on-flag to another register).
static inline float& trailWidth(cSpeedBoostFX* self)
{
    return self->mWidth;
}

static inline void Trail_66B8(cSpeedBoostFX* self, const t4Vector& pos, int on, float k, float speed)
{
    if (on) {
        int prev = self->mStreamBufHead;
        self->mStreamBufHead++;
        self->mStreamBufHead %= 20;
        if (self->mStreamBufLen < self->mMaxStreamerSegments) {
            self->mStreamBufLen++;
        }
        self->mStreamBuf[self->mStreamBufHead] = self->mStreamBuf[prev];
        t4Vector d = Vec4Scale(pos, 1.4f);
        for (int i = 0; i < 20; i++) {
            Vec4SubInPlaceSplit(self->mStreamBuf[i].l, d);
            Vec4AddInPlaceSplit(self->mStreamBuf[i].r, d);
        }
    } else {
        self->mStreamBufLen = Approach_66B8(self->mStreamBufLen, 0, 1);
    }
    if (self->mStreamBufLen > 0) {
        cRider& o = *self;
        t4Vector a = BonePos_66B8(&o, o.mBoneHips);
        t4Vector b = BonePos_66B8(&o, o.LHandSkelIndex);
        t4Vector c = BonePos_66B8(&o, o.RHandSkelIndex);
        if (Vec4Dot(b, pos) < Vec4Dot(c, pos)) {
            self->mStreamBuf[self->mStreamBufHead].l = Vec4Sub(b, Vec4Scale(a, 0.7f));
            self->mStreamBuf[self->mStreamBufHead].r = Vec4Sub(c, Vec4Scale(a, 0.7f));
        } else {
            self->mStreamBuf[self->mStreamBufHead].l = Vec4Sub(c, Vec4Scale(a, 0.7f));
            self->mStreamBuf[self->mStreamBufHead].r = Vec4Sub(b, Vec4Scale(a, 0.7f));
        }
        self->mVOffset -= k * (speed * (1.0f / 60.0f));
        if (self->mVOffset < 0.0f) {
            self->mVOffset += 1.0f;
        }
        if (1.0f < self->mVOffset) {
            self->mVOffset -= 1.0f;
        }
    }
}

/**
 * Updates a rider's speed boost streamers: picks the ribbon by the uber level and grows or fades the trail.
 *
 * The ribbon texture is 61 at uber level 11, 60 while a power-up boost runs, 59 (red) at level 10 or more, 58
 * (orange) at 5 or more, otherwise 57. On the ground with a boost running, the trail length and width follow
 * the boost and speed; otherwise they fade by 5 % a frame. The trail is cleared on landing.
 */
void cSpeedBoostFX::update()
{
    int air = (static_cast<cRider*>(this))->getMotionState() == MS_Air;
    int on = 0;
    if (!air) {
        cRider* riderPtr = this;
        if (0.0f < riderPtr->mBoostStrength || 0.0f < riderPtr->mPowerUpBoostTimer) {
            on = 1;
        }
    }
    if (mWasInAir != 0 && !air) {
        mStreamBufLen = 0;
        mSpeedBoostTrailCurrentLength = 0.0f;
        mSpeedBoostTrailNumSegs = 0;
    }
    mWasInAir = air;
    cRider* riderPtr = this;
    float k = 0.002f;
    int type = riderPtr->mUberLevel;
    if (type == eUS_UltraUber) {
        k = 0.01f;
        mCurrentTexture = 61;
    } else if (0.01f < riderPtr->mPowerUpBoostTimer || cPowerUpFXToggles::m_TestSpeedBoostRibbon != 0) {
        k = 0.01f;
        mCurrentTexture = 60;
    } else if (type >= 10 || cPowerUpFXToggles::m_TestRedRibbon != 0) {
        k = 0.01f;
        mCurrentTexture = 59;
    } else if (type >= 5 || cPowerUpFXToggles::m_TestOrangeRibbon != 0) {
        k = 0.005f;
        mCurrentTexture = 58;
    } else {
        mCurrentTexture = 57;
    }
    riderPtr = this;
    float speed = Vec4Length(riderPtr->mVelocity);
    if (on) {
        float boostAmt = Clamp_66B8(Max_66B8(riderPtr->mPowerUpBoostTimer, riderPtr->mBoostStrength), 0.0f, 1.0f);
        mTrailLength = (boostAmt * 400.0f + 400.0f) * (speed / kph2cps(120.0f));
        trailWidth(this) = (riderPtr->mUberLevel == eUS_UltraUber) ? 50.0f : boostAmt * 9.0f + 6.0f;
        mAlpha = 1.0f;
    } else {
        mTrailLength *= 0.95f;
        mAlpha *= 0.95f;
        trailWidth(this) *= 0.95f;
    }
    if (cPowerUpFXToggles::m_EnableSpeedBoostStreamers != 0) {
        t4Vector pos = mMatrix.row[0];
        Trail_66B8(this, pos, on, k, speed);
    }
    UpdateSpeedBoostTrail();
}
#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", cSpeedBoostFX_UpdateSpeedBoostTrail);
#ifdef SKIP_ASM
#define WAKE_MAX_E6C08(a, b) ((a) > (b) ? (a) : (b))

static inline t4Vector wakeRowE6C08(cRider* rider, int k)
{
    return ((t4Vector*)((char*)rider->mAnimModel->SkelMatrices + (rider->mBoneBoardChild << 6)))[k];
}

// Pull a corner down onto the ground plane, 10 units below.
static inline t4Vector wakeDropE6C08(cSpeedBoostFX* self, const t4Vector& c, const t4Vector& d)
{
    return Vec4Sub(c, Vec4Scale(self->mGroundNormal, Vec4Dot(self->mGroundNormal, d) - 10.0f));
}

/**
 * Adds this frame's sample to a rider's speed-boost trail and trims the trail to its maximum length.
 *
 * Works only while the maximum length (+0x4) or the current total (+0x18) is positive and the rider moves. A sample
 * takes the ring's next slot (30 entries of 0x1C bytes at +0x50, head +0x30, count +0x14; a full ring drops its oldest
 * length from the total) and adds the distance from the last position (+0x20, from kRiderVt_getPosition). The board's
 * corners are the mBoneBoardChild position +-75 along its row 0 (reversed when IsRidingFakie) and +-17.5 along row 2;
 * with PressMode one end is pushed 150 further by the layer-2 animation. Measured along the side axis (mVelocity x
 * mGroundNormal, kept facing the previous one at +0x40), the two outermost corners are projected onto the ground plane
 * (10 units above mGroundContactPoint) and stored as the sample's edges. Then the oldest samples are dropped while the
 * total exceeds the maximum, keeping at least 3 when the maximum is above 1. cSpeedBoostFX_update calls it.
 */
void cSpeedBoostFX::UpdateSpeedBoostTrail()
{
    if (0.0f < mTrailLength || 0.0f < mSpeedBoostTrailCurrentLength) {
        if (0.0f < Vec4Length(mVelocity)) {
            tSpeedBoostTrailSeg* ring;
            if (mSpeedBoostTrailNumSegs == kMaxTrailSegs) {
                mSpeedBoostTrailCurrentLength -= mSpeedBoostTrail[(mSpeedBoostTrailCurrentSeg + 29) % 30].mLength;
                ring = mSpeedBoostTrail;
            } else {
                ring = mSpeedBoostTrail;
                mSpeedBoostTrailNumSegs++;
            }
            mSpeedBoostTrailCurrentSeg = (mSpeedBoostTrailCurrentSeg + 29) % 30;
            t4Vector pos = *getPosition();
            t4Vector boardPos = wakeRowE6C08(static_cast<cRider*>(this), 3);
            t4Vector boardSide = wakeRowE6C08(static_cast<cRider*>(this), 2);
            t4Vector boardFwd = wakeRowE6C08(static_cast<cRider*>(this), 0);
            if (IsRidingFakie != 0) {
                boardFwd = Vec4Scale(boardFwd, -1.0f);
            }
            float dist;
            if (mSpeedBoostTrailNumSegs >= 2) {
                dist = Vec4Length(Vec4Sub(pos, mSpeedBoostTrailLastPos));
            } else {
                dist = 0.0f;
            }
            mSpeedBoostTrailLastPos = pos;
            ring[mSpeedBoostTrailCurrentSeg].mLength = 0.0f;
            ring[(mSpeedBoostTrailCurrentSeg + 1) % 30].mLength = dist;
            mSpeedBoostTrailCurrentLength += dist;
            t4Vector noseNeg = Vec4Sub(Vec4Add(boardPos, Vec4Scale(boardFwd, 75.0f)), Vec4Scale(boardSide, 17.5f));
            t4Vector nosePos = Vec4Add(Vec4Add(boardPos, Vec4Scale(boardFwd, 75.0f)), Vec4Scale(boardSide, 17.5f));
            t4Vector tailNeg = Vec4Sub(Vec4Sub(boardPos, Vec4Scale(boardFwd, 75.0f)), Vec4Scale(boardSide, 17.5f));
            t4Vector tailPos = Vec4Add(Vec4Sub(boardPos, Vec4Scale(boardFwd, 75.0f)), Vec4Scale(boardSide, 17.5f));
            float lean = 0.0f;
            if (PressMode != 0) {
                int curID = mRiderAnim->getCurrentAnimID(2);
                if ((curID >= kAID_NoseChangeFakie && curID <= kAID_NoseBalance) || curID == kAID_TailPivotL ||
                    curID == kAID_TailPivotR) {
                    lean = 1.0f;
                } else {
                    lean = -1.0f;
                }
            }
            if (0.0f < lean) {
                Vec4AddInPlaceSplit(tailNeg, Vec4Scale(Vec4Scale(boardFwd, 150.0f), lean));
                Vec4AddInPlaceSplit(tailPos, Vec4Scale(Vec4Scale(boardFwd, 150.0f), lean));
            } else if (lean < 0.0f) {
                Vec4AddInPlaceSplit(noseNeg, Vec4Scale(Vec4Scale(boardFwd, 150.0f), lean));
                Vec4AddInPlaceSplit(nosePos, Vec4Scale(Vec4Scale(boardFwd, 150.0f), lean));
            }
            t4Vector n = Vec3Cross(mVelocity, mGroundNormal);
            if (Vec4Dot(n, mLastSide) < 0.0f) {
                n = Vec4Scale(n, -1.0f);
            }
            mLastSide = n;
            t4Vector noseNegOff = Vec4Sub(noseNeg, mGroundContactPoint);
            t4Vector nosePosOff = Vec4Sub(nosePos, mGroundContactPoint);
            t4Vector tailNegOff = Vec4Sub(tailNeg, mGroundContactPoint);
            t4Vector tailPosOff = Vec4Sub(tailPos, mGroundContactPoint);
            float noseNegDist = Vec4Dot(noseNegOff, n);
            float nosePosDist = Vec4Dot(nosePosOff, n);
            float tailNegDist = Vec4Dot(tailNegOff, n);
            float tailPosDist = Vec4Dot(tailPosOff, n);
            float invMaxD = DIVF_EXPR(1.0f, WAKE_MAX_E6C08(AbsF(noseNegDist),
                                                           WAKE_MAX_E6C08(AbsF(nosePosDist),
                                                                          WAKE_MAX_E6C08(AbsF(tailNegDist),
                                                                                         AbsF(tailPosDist)))));
            float noseNegNorm = noseNegDist * invMaxD;
            float nosePosNorm = nosePosDist * invMaxD;
            float tailNegNorm = tailNegDist * invMaxD;
            float tailPosNorm = tailPosDist * invMaxD;
            t4Vector lo;
            t4Vector hi;
            if (noseNegNorm < nosePosNorm && noseNegNorm < tailNegNorm + 0.5f && noseNegNorm < tailPosNorm + 0.5f) {
                lo = wakeDropE6C08(this, noseNeg, noseNegOff);
            } else if (nosePosNorm < noseNegNorm && nosePosNorm < tailNegNorm + 0.5f && nosePosNorm < tailPosNorm + 0.5f) {
                lo = wakeDropE6C08(this, nosePos, nosePosOff);
            } else if (tailNegNorm < noseNegNorm && tailNegNorm < nosePosNorm && tailNegNorm < tailPosNorm) {
                lo = wakeDropE6C08(this, tailNeg, tailNegOff);
            } else {
                lo = wakeDropE6C08(this, tailPos, tailPosOff);
            }
            if (nosePosNorm <= noseNegNorm && tailNegNorm - 0.5f <= noseNegNorm && tailPosNorm - 0.5f <= noseNegNorm) {
                hi = wakeDropE6C08(this, noseNeg, noseNegOff);
            } else if (noseNegNorm <= nosePosNorm && tailNegNorm - 0.5f <= nosePosNorm && tailPosNorm - 0.5f <= nosePosNorm) {
                hi = wakeDropE6C08(this, nosePos, nosePosOff);
            } else if (noseNegNorm <= tailNegNorm && nosePosNorm <= tailNegNorm && tailPosNorm <= tailNegNorm) {
                hi = wakeDropE6C08(this, tailNeg, tailNegOff);
            } else {
                hi = wakeDropE6C08(this, tailPos, tailPosOff);
            }
            mSpeedBoostTrail[mSpeedBoostTrailCurrentSeg].mLeft = t3VectorInit(lo.x, lo.y, lo.z);
            mSpeedBoostTrail[mSpeedBoostTrailCurrentSeg].mRight = t3VectorInit(hi.x, hi.y, hi.z);
        }
    }
    int keep = 0;
    if (1.0f < mTrailLength) {
        keep = 3;
    }
    while (keep < mSpeedBoostTrailNumSegs && mTrailLength < mSpeedBoostTrailCurrentLength) {
        mSpeedBoostTrailCurrentLength -= mSpeedBoostTrail[(mSpeedBoostTrailCurrentSeg + mSpeedBoostTrailNumSegs - 1) % 30].mLength;
        mSpeedBoostTrailNumSegs--;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", cSpeedBoostFX_render);
#ifdef SKIP_ASM
// The x, y, z of a vertex position from a trail corner (On Tour t4Vector = t3Vector form).
static inline void setXYZ(t4Vector& v, const t3Vector& p)
{
    v.x = p.x;
    v.y = p.y;
    v.z = p.z;
}

// PORT: PS2-only VU0 inline asm (vector * scalar).
static inline t4VectorCtor scale_7A10(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline t4VectorCtor add_7A10(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline t4VectorCtor sub_7A10(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// The rider's hip bone position (row 3 of its bone matrix).
static inline t4Vector bonePos_7A10(cRider* rider)
{
    const t4Matrix& hips = rider->mAnimModel->SkelMatrices[rider->mBoneHips];
    return hips.row[3];
}

// Fills vertex i of a strip: colour (alpha scaled to 0..128), q = 1, position, then st.
static inline void setVtx_7A10(tBxVertex* base, int i, float s, float t, const tARGB& c, const t4Vector& p)
{
    tBxVertex* vx = &base[i];
    vx->r = (int)(c.R * 255.0f);
    vx->g = (int)(c.G * 255.0f);
    vx->b = (int)(c.B * 255.0f);
    vx->a = (int)(c.A * 128.0f);
    vx->one = 1.0f;
    vx->p = p;
    vx->u = s;
    vx->v = t;
}

/**
 * Draws a rider's speed boost: two ribbons through the trail points and a strip along the trail segments.
 *
 * The ribbons fade with the square of their distance from the newest point; the strip fades along its length.
 * Nothing is drawn when the trail is empty, short (under 3) or nearly transparent, or when
 * cPowerUpFXToggles::m_EnableSpeedBoostFX is off.
 */
void cSpeedBoostFX::render()
{
    if (mStreamBufLen == 0 || mTrailLength < 3.0f || mAlpha < 0.05f
        || cPowerUpFXToggles::m_EnableSpeedBoostFX == 0)
        return;
    ((cGfx_DAB8*)GrMan_boardwakefx)->PushState();
    *((cGfx_DAB8*)GrMan_boardwakefx)->stateTop = sDrawState_s_defaultDrawState_DAB8;
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = GrMan->getEffectTexMap(mCurrentTexture);
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f0_2 = 0;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->SetF22(1);
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f4_23 = 0;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f4_20 = 0;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f4_12 = 20;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f4_0 = 2;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f8_10 = 0;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f8_5 = 7;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f4_2 = 7;
    {
        tBxVertex left[42];
        tBxVertex right[42];
        int n = 0;
        int vertIdx = 0;
        float k = DIVF_EXPR(1.0f, (float)((mStreamBufLen - 1) * (mStreamBufLen - 1)));
        t4VectorCtor offs = scale_7A10(bonePos_7A10(this), 0.7f);
        tARGB col;
        col.A = 1.0f;
        col.R = 1.0f;
        col.G = 1.0f;
        col.B = 1.0f;
        t4VectorCtor pa, pb;
        float dv = 1.0f / (float)mStreamBufLen;
        float x = 0.0f;
        float texV = mVOffset;
        t4Vector dir = mMatrix.row[0];
        t4VectorCtor side = scale_7A10(dir, mWidth * 0.5f);
        int idx = mStreamBufHead;
        for (int i = 0; i < mStreamBufLen; i++) {
            if (idx < 0)
                idx = 19;
            col.A = mAlpha * (1.0f - x * x * k);
            if (col.A < 0.0f)
                col.A = 0.0f;
            n += 2;
            pa = add_7A10(mStreamBuf[idx].l, offs);
            pb = add_7A10(mStreamBuf[idx].r, offs);
            idx--;
            x += 1.0f;
            setVtx_7A10(left, vertIdx, 0.0f, texV, col, sub_7A10(pa, side));
            setVtx_7A10(right, vertIdx, 0.0f, texV, col, sub_7A10(pb, side));
            vertIdx++;
            setVtx_7A10(left, vertIdx, 1.0f, texV, col, add_7A10(pa, side));
            setVtx_7A10(right, vertIdx, 1.0f, texV, col, add_7A10(pb, side));
            vertIdx++;
            texV += dv;
        }
        if (n >= 4) {
            GrMan->RenderTriStrip(n, left, 0);
            GrMan->RenderTriStrip(n, right, 0);
        }
    }
    if (mSpeedBoostTrailNumSegs >= 2) {
#ifdef HOST
        // The PS2 builds the strip in place in its packet buffer (cPS2GraphicsMan's own packet calls); a host
        // renderer takes it through the RenderTriStrip slot (copied: not static).
        tBxVertex strip[2 * kMaxTrailSegs];
        tBxVertex* verts = strip;
#else
        cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
        tBxVertex* verts = (tBxVertex*)gfx->beginTriStripPacket(mSpeedBoostTrailNumSegs * 2);
#endif /* HOST */
        float len = MinOf(mTrailLength, mSpeedBoostTrailCurrentLength);
        float acc = 0.0f;
        int j;
        int vertIdx = 0;
        for (j = 0; j < mSpeedBoostTrailNumSegs; j++) {
            acc += mSpeedBoostTrail[j].mLength;
            float trailFrac = DIVF_EXPR(acc, len);
            float vv = mVOffset + trailFrac;
            float al = wakeClampE058(mAlpha * (1.0f - trailFrac), 0.0f, 1.0f);
            tARGB vertColour;
            vertColour.A = wakeClampE058(al, 0.0f, 1.0f);
            vertColour.R = 1.0f;
            vertColour.G = 1.0f;
            vertColour.B = 1.0f;
            int si = (mSpeedBoostTrailCurrentSeg + j) % 30;
            t4VectorCtor pos;
            setXYZ(pos, mSpeedBoostTrail[si].mLeft);
            pos.w = 1.0f;
            setVtx_7A10(verts, vertIdx++, 0.0f, vv, vertColour, pos);
            setXYZ(pos, mSpeedBoostTrail[si].mRight);
            pos.w = 1.0f;
            setVtx_7A10(verts, vertIdx++, 1.0f, vv, vertColour, pos);
        }
#ifdef HOST
        GrMan->RenderTriStrip(vertIdx, verts, 0);
#else
        gfx->endTriStripPacket();
#endif /* HOST */
    }
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop--;
}
#endif
