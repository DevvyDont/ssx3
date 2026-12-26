#include "common.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "animation/rideranimbase.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "eefpu.h"
#include "minmax.h"
#include "object/being.h"
#include "render/2drender.h"
#include "render/ps2graphicsman.h"
#include "units.h"
#include "visualfx/fxloader.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/speedboostfx", cSpeedBoostFX_cSpeedBoostFX);
#ifdef SKIP_ASM
// EA's names; in units, unless they say otherwise.
static const float kSpeedBoostTrailBoardHalfLength = 75.0f;
static const float kSpeedBoostTrailBoardHalfWidth = 17.5f;
static const float kMinSpeedBoostLength = 400.0f;       // at 120 km/h
static const float kMaxSpeedBoostLength = 800.0f;
static const float kMinSpeedBoostWidth = 6.0f;
static const float kMaxSpeedBoostWidth = 15.0f;
static const float kExtraUpwards = 10.0f;               // what the trail floats above the ground
static const float kLowVOffsetSpeed = 0.002f;           // how fast the texture runs, by the boost's colour
static const float kMediumVOffsetSpeed = 0.005f;
static const float kHighVOffsetSpeed = 0.01f;
static const float kPickupVOffsetSpeed = 0.01f;
// How much of the rider's own movement the streamers are carried along with.
static const float kSpeedBoostStreamOffsetFade = 0.7f;

cSpeedBoostFX::cSpeedBoostFX()
{
    mStreamBuf = new ("cSpeedBoostStreamerFX", 0, 0) tSpeedBoostStreamerSeg[kNumStreamerSegs];
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", _$_13cSpeedBoostFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cSpeedBoostFX::~cSpeedBoostFX()
{
    if (mStreamBuf != 0) cMemMan_free(mStreamBuf);
#ifndef HOST
    // The PS2 renderer's screen fade (cPS2GraphicsMan's own, no cGraphicsMan slot); a host renderer has none yet.
    GrMan->setScreenFade(0.0f);
#endif /* !HOST */
}
#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", reset__13cSpeedBoostFX);
#ifdef SKIP_ASM
void cSpeedBoostFX::reset()
{
    mCurrentTexture = kEffectTex_YellowRibbon;
    mAlpha = 0.0f;
    mLastSide = t4Vector(1.0f, 0.0f, 0.0f, 1.0f);
    mWidth = 0.0f;
    mVOffset = 0.0f;
    mSpeedBoostTrailCurrentLength = 0.0f;
    mSpeedBoostTrailNumSegs = 0;
    mSpeedBoostTrailCurrentSeg = 0;
    mStreamBufLen = 0;
    mStreamBufHead = 0;
    mMaxStreamerSegments = (mViewIndex >= 0) ? kNumStreamerSegs : 18;       // shorter for a rider nobody plays
    mWasInAir = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", update__13cSpeedBoostFX);
#ifdef SKIP_ASM
static inline int approach(int x, int target, int step)
{
    if (target + step < x) return x - step;
    if (x < target - step) return x + step;
    return target;
}

// The streamers, two ribbons from the rider's hands: while boosting they grow, and spread to the sides.
static inline void updateStreamers(cSpeedBoostFX* fx, const t4Vector& side, int boosting, float vOffsetSpeed,
                                   float speed)
{
    if (boosting) {
        int last = fx->mStreamBufHead;
        fx->mStreamBufHead++;
        fx->mStreamBufHead %= cSpeedBoostFX::kNumStreamerSegs;
        if (fx->mStreamBufLen < fx->mMaxStreamerSegments) {
            fx->mStreamBufLen++;
        }
        fx->mStreamBuf[fx->mStreamBufHead] = fx->mStreamBuf[last];
        t4Vector spread = side * 1.4f;
        for (int i = 0; i < cSpeedBoostFX::kNumStreamerSegs; i++) {
            fx->mStreamBuf[i].l -= spread;
            fx->mStreamBuf[i].r += spread;
        }
    } else {
        fx->mStreamBufLen = approach(fx->mStreamBufLen, 0, 1);
    }
    if (fx->mStreamBufLen > 0) {
        cRider& rider = *fx;
        t4Vector hips = rider.mAnimModel->getBonePosition(rider.mBoneHips);
        t4Vector leftHand = rider.mAnimModel->getBonePosition(rider.LHandSkelIndex);
        t4Vector rightHand = rider.mAnimModel->getBonePosition(rider.RHandSkelIndex);
        if (Vec4Dot(leftHand, side) < Vec4Dot(rightHand, side)) {
            fx->mStreamBuf[fx->mStreamBufHead].l = leftHand - hips * kSpeedBoostStreamOffsetFade;
            fx->mStreamBuf[fx->mStreamBufHead].r = rightHand - hips * kSpeedBoostStreamOffsetFade;
        } else {
            fx->mStreamBuf[fx->mStreamBufHead].l = rightHand - hips * kSpeedBoostStreamOffsetFade;
            fx->mStreamBuf[fx->mStreamBufHead].r = leftHand - hips * kSpeedBoostStreamOffsetFade;
        }
        fx->mVOffset -= vOffsetSpeed * (speed * (1.0f / 60.0f));
        if (fx->mVOffset < 0.0f) fx->mVOffset += 1.0f;
        if (1.0f < fx->mVOffset) fx->mVOffset -= 1.0f;
    }
}

// The colour of the ribbons goes by the uber level, then by the boost power-up. While the rider boosts on the ground
// they are as long as the boost is strong and the rider fast; then they shrink by 5 % a frame.
void cSpeedBoostFX::update()
{
    int inAir = getMotionState() == MS_Air;
    int boosting = 0;
    if (!inAir) {
        if (0.0f < mBoostStrength || 0.0f < mPowerUpBoostTimer) {
            boosting = 1;
        }
    }
    if (mWasInAir && !inAir) {
        mStreamBufLen = 0;
        mSpeedBoostTrailCurrentLength = 0.0f;
        mSpeedBoostTrailNumSegs = 0;
    }
    mWasInAir = inAir;
    float vOffsetSpeed = kLowVOffsetSpeed;
    if (mUberLevel == eUS_UltraUber) {
        vOffsetSpeed = kPickupVOffsetSpeed;
        mCurrentTexture = kEffectTex_PurpleRibbon;
    } else if (0.01f < mPowerUpBoostTimer || cPowerUpFXToggles::m_TestSpeedBoostRibbon != 0) {
        vOffsetSpeed = kPickupVOffsetSpeed;
        mCurrentTexture = kEffectTex_BlueRibbon;
    } else if (mUberLevel >= 10 || cPowerUpFXToggles::m_TestRedRibbon != 0) {
        vOffsetSpeed = kHighVOffsetSpeed;
        mCurrentTexture = kEffectTex_RedRibbon;
    } else if (mUberLevel >= 5 || cPowerUpFXToggles::m_TestOrangeRibbon != 0) {
        vOffsetSpeed = kMediumVOffsetSpeed;
        mCurrentTexture = kEffectTex_OrangeRibbon;
    } else {
        mCurrentTexture = kEffectTex_YellowRibbon;
    }
    float speed = Vec4Length(mVelocity);
    if (boosting) {
        float boost = bracket(0.0f, MaxOf(mPowerUpBoostTimer, mBoostStrength), 1.0f);
        mTrailLength = (boost * (kMaxSpeedBoostLength - kMinSpeedBoostLength) + kMinSpeedBoostLength) *
                       (speed / kph2cps(120.0f));
        mWidth = (mUberLevel == eUS_UltraUber)
                     ? 50.0f
                     : boost * (kMaxSpeedBoostWidth - kMinSpeedBoostWidth) + kMinSpeedBoostWidth;
        mAlpha = 1.0f;
    } else {
        mTrailLength *= 0.95f;
        mAlpha *= 0.95f;
        mWidth *= 0.95f;
    }
    if (cPowerUpFXToggles::m_EnableSpeedBoostStreamers != 0) {
        t4Vector side = getSide();
        updateStreamers(this, side, boosting, vOffsetSpeed, speed);
    }
    UpdateSpeedBoostTrail();
}
#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", UpdateSpeedBoostTrail__13cSpeedBoostFX);
#ifdef SKIP_ASM
// A corner of the board, moved straight down to just above the ground. @p fromContact: the corner from the contact
// point.
static inline t4Vector dropToGround(cSpeedBoostFX* fx, const t4Vector& corner, const t4Vector& fromContact)
{
    return corner - fx->mGroundNormal * (Vec4Dot(fx->mGroundNormal, fromContact) - kExtraUpwards);
}

// The trail on the snow: adds a segment as wide as the board is across the way it goes, and drops the oldest ones that
// make it too long.
void cSpeedBoostFX::UpdateSpeedBoostTrail()
{
    if (0.0f < mTrailLength || 0.0f < mSpeedBoostTrailCurrentLength) {
        if (0.0f < Vec4Length(mVelocity)) {
            if (mSpeedBoostTrailNumSegs == kMaxTrailSegs) {
                mSpeedBoostTrailCurrentLength -=
                    mSpeedBoostTrail[(mSpeedBoostTrailCurrentSeg + kMaxTrailSegs - 1) % kMaxTrailSegs].mLength;
            } else {
                mSpeedBoostTrailNumSegs++;
            }
            mSpeedBoostTrailCurrentSeg = (mSpeedBoostTrailCurrentSeg + kMaxTrailSegs - 1) % kMaxTrailSegs;
            t4Vector position = *getPosition();
            t4Vector board = mAnimModel->getBonePosition(mBoneBoardChild);
            t4Vector boardSide = mAnimModel->getBone(mBoneBoardChild).getZAxis();
            t4Vector boardForward = mAnimModel->getBone(mBoneBoardChild).getXAxis();
            if (IsRidingFakie) {
                boardForward = boardForward * -1.0f;
            }
            float length;
            if (mSpeedBoostTrailNumSegs >= 2) {
                length = Vec4Length(position - mSpeedBoostTrailLastPos);
            } else {
                length = 0.0f;
            }
            mSpeedBoostTrailLastPos = position;
            mSpeedBoostTrail[mSpeedBoostTrailCurrentSeg].mLength = 0.0f;
            mSpeedBoostTrail[(mSpeedBoostTrailCurrentSeg + 1) % kMaxTrailSegs].mLength = length;
            mSpeedBoostTrailCurrentLength += length;

            // The board's corners. In a press the end that is up reaches further.
            t4Vector noseLeft = board + boardForward * kSpeedBoostTrailBoardHalfLength
                                - boardSide * kSpeedBoostTrailBoardHalfWidth;
            t4Vector noseRight = board + boardForward * kSpeedBoostTrailBoardHalfLength
                                 + boardSide * kSpeedBoostTrailBoardHalfWidth;
            t4Vector tailLeft = board - boardForward * kSpeedBoostTrailBoardHalfLength
                                - boardSide * kSpeedBoostTrailBoardHalfWidth;
            t4Vector tailRight = board - boardForward * kSpeedBoostTrailBoardHalfLength
                                 + boardSide * kSpeedBoostTrailBoardHalfWidth;
            float press = 0.0f;
            if (PressMode != 0) {
                int anim = mRiderAnim->getCurrentAnimID(2);
                if ((anim >= kAID_NoseChangeFakie && anim <= kAID_NoseBalance) || anim == kAID_TailPivotL ||
                    anim == kAID_TailPivotR) {
                    press = 1.0f;
                } else {
                    press = -1.0f;
                }
            }
            if (0.0f < press) {
                tailLeft += boardForward * 150.0f * press;
                tailRight += boardForward * 150.0f * press;
            } else if (press < 0.0f) {
                noseLeft += boardForward * 150.0f * press;
                noseRight += boardForward * 150.0f * press;
            }

            // Across the way it goes, on the same side as last time.
            t4Vector side = Vec3Cross(mVelocity, mGroundNormal);
            if (Vec4Dot(side, mLastSide) < 0.0f) {
                side = side * -1.0f;
            }
            mLastSide = side;
            t4Vector noseLeftOffset = noseLeft - mGroundContactPoint;
            t4Vector noseRightOffset = noseRight - mGroundContactPoint;
            t4Vector tailLeftOffset = tailLeft - mGroundContactPoint;
            t4Vector tailRightOffset = tailRight - mGroundContactPoint;
            float noseLeftDist = Vec4Dot(noseLeftOffset, side);
            float noseRightDist = Vec4Dot(noseRightOffset, side);
            float tailLeftDist = Vec4Dot(tailLeftOffset, side);
            float tailRightDist = Vec4Dot(tailRightOffset, side);
            float scale = DIVF_EXPR(1.0f, MAX(AbsF(noseLeftDist), MAX(AbsF(noseRightDist),
                                                                      MAX(AbsF(tailLeftDist), AbsF(tailRightDist)))));
            noseLeftDist *= scale;
            noseRightDist *= scale;
            tailLeftDist *= scale;
            tailRightDist *= scale;

            // The outermost corners become the segment's edges; the nose's, unless the tail is well further out.
            t4Vector left;
            t4Vector right;
            if (noseLeftDist < noseRightDist && noseLeftDist < tailLeftDist + 0.5f &&
                noseLeftDist < tailRightDist + 0.5f) {
                left = dropToGround(this, noseLeft, noseLeftOffset);
            } else if (noseRightDist < noseLeftDist && noseRightDist < tailLeftDist + 0.5f &&
                       noseRightDist < tailRightDist + 0.5f) {
                left = dropToGround(this, noseRight, noseRightOffset);
            } else if (tailLeftDist < noseLeftDist && tailLeftDist < noseRightDist && tailLeftDist < tailRightDist) {
                left = dropToGround(this, tailLeft, tailLeftOffset);
            } else {
                left = dropToGround(this, tailRight, tailRightOffset);
            }
            if (noseRightDist <= noseLeftDist && tailLeftDist - 0.5f <= noseLeftDist &&
                tailRightDist - 0.5f <= noseLeftDist) {
                right = dropToGround(this, noseLeft, noseLeftOffset);
            } else if (noseLeftDist <= noseRightDist && tailLeftDist - 0.5f <= noseRightDist &&
                       tailRightDist - 0.5f <= noseRightDist) {
                right = dropToGround(this, noseRight, noseRightOffset);
            } else if (noseLeftDist <= tailLeftDist && noseRightDist <= tailLeftDist && tailRightDist <= tailLeftDist) {
                right = dropToGround(this, tailLeft, tailLeftOffset);
            } else {
                right = dropToGround(this, tailRight, tailRightOffset);
            }
            mSpeedBoostTrail[mSpeedBoostTrailCurrentSeg].mLeft = t3Vector(left);
            mSpeedBoostTrail[mSpeedBoostTrailCurrentSeg].mRight = t3Vector(right);
        }
    }
    int minSegs = 0;
    if (1.0f < mTrailLength) {
        minSegs = 3;
    }
    while (minSegs < mSpeedBoostTrailNumSegs && mTrailLength < mSpeedBoostTrailCurrentLength) {
        int oldest = (mSpeedBoostTrailCurrentSeg + mSpeedBoostTrailNumSegs - 1) % kMaxTrailSegs;
        mSpeedBoostTrailCurrentLength -= mSpeedBoostTrail[oldest].mLength;
        mSpeedBoostTrailNumSegs--;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/speedboostfx", render__13cSpeedBoostFX);
#ifdef SKIP_ASM
// Draws the two streamers, fading out with the square of the distance, and the trail on the snow.
void cSpeedBoostFX::render()
{
    if (mStreamBufLen == 0 || mTrailLength < 3.0f || mAlpha < 0.05f || cPowerUpFXToggles::m_EnableSpeedBoostFX == 0) {
        return;
    }
    GrMan->PushDrawState();
    GrMan->SetDefaultDrawState();
    GrMan->SetTexture(GrMan->getEffectTexMap(mCurrentTexture), 0);
    GrMan->SetTextureClamp(GM_CLAMP_WRAPU_WRAPV, 0);
    GrMan->SetDepthMask(1);
    GrMan->SetPixelTest(GM_DEPTH_GREATER, GM_ATEST_NONE, 20);
    GrMan->SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    GrMan->SetDrawLayer(GM_DRAWLAYER_FX);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE, 0);
    {
        tBxVertex left[2 * kNumStreamerSegs + 2];
        tBxVertex right[2 * kNumStreamerSegs + 2];
        int numVertices = 0;
        int k = 0;
        float invLengthSq = DIVF_EXPR(1.0f, (float)((mStreamBufLen - 1) * (mStreamBufLen - 1)));
        t4Vector offset = mAnimModel->getBonePosition(mBoneHips) * kSpeedBoostStreamOffsetFade;
        tARGB colour(1.0f, 1.0f, 1.0f, 1.0f);
        t4Vector l;
        t4Vector r;
        float dv = 1.0f / (float)mStreamBufLen;
        float age = 0.0f;
        float v = mVOffset;
        t4Vector riderSide = getSide();
        t4Vector half = riderSide * (mWidth * 0.5f);
        int seg = mStreamBufHead;
        for (int i = 0; i < mStreamBufLen; i++) {
            if (seg < 0) seg = kNumStreamerSegs - 1;
            colour.A = mAlpha * (1.0f - age * age * invLengthSq);
            if (colour.A < 0.0f) colour.A = 0.0f;
            numVertices += 2;
            l = mStreamBuf[seg].l + offset;
            r = mStreamBuf[seg].r + offset;
            seg--;
            age += 1.0f;
            SetVertex(left[k], 0.0f, v, colour, l - half);
            SetVertex(right[k], 0.0f, v, colour, r - half);
            k++;
            SetVertex(left[k], 1.0f, v, colour, l + half);
            SetVertex(right[k], 1.0f, v, colour, r + half);
            k++;
            v += dv;
        }
        if (numVertices >= 4) {
            GrMan->RenderTriStrip(numVertices, left, 0);
            GrMan->RenderTriStrip(numVertices, right, 0);
        }
    }
    if (mSpeedBoostTrailNumSegs >= 2) {
#ifdef HOST
        // The PS2 builds the strip in place in its packet buffer (cPS2GraphicsMan's own packet calls); a host
        // renderer takes it through the RenderTriStrip slot (copied: not static).
        tBxVertex strip[2 * kMaxTrailSegs];
        tBxVertex* vertices = strip;
#else
        cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
        tBxVertex* vertices = (tBxVertex*)gfx->beginTriStripPacket(mSpeedBoostTrailNumSegs * 2);
#endif /* HOST */
        float length = MinOf(mTrailLength, mSpeedBoostTrailCurrentLength);
        float distance = 0.0f;
        int k = 0;
        for (int i = 0; i < mSpeedBoostTrailNumSegs; i++) {
            distance += mSpeedBoostTrail[i].mLength;
            float fraction = DIVF_EXPR(distance, length);
            float v = mVOffset + fraction;
            float alpha = bracket(0.0f, mAlpha * (1.0f - fraction), 1.0f);
            tARGB colour;
            colour.A = bracket(0.0f, alpha, 1.0f);
            colour.R = 1.0f;
            colour.G = 1.0f;
            colour.B = 1.0f;
            int seg = (mSpeedBoostTrailCurrentSeg + i) % kMaxTrailSegs;
            t4Vector position;
            position.setXYZ(mSpeedBoostTrail[seg].mLeft);
            position.w = 1.0f;
            SetVertex(vertices, k++, 0.0f, v, colour, position);
            position.setXYZ(mSpeedBoostTrail[seg].mRight);
            position.w = 1.0f;
            SetVertex(vertices, k++, 1.0f, v, colour, position);
        }
#ifdef HOST
        GrMan->RenderTriStrip(k, vertices, 0);
#else
        gfx->endTriStripPacket();
#endif /* HOST */
    }
    GrMan->PopDrawState();
}
#endif
