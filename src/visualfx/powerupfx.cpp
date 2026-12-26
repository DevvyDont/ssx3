#include "common.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "animation/rideranimbase.h"
#include "bx/math3d.h"
#include "bx/matrixvu.h"
#include "render/2drender.h"
#include "render/ps2graphicsman.h"
#include "visualfx/fxloader.h"
#include "visualfx/fxrand.h"

//100%
INCLUDE_ASM("visualfx/powerupfx", cPunchFX_cPunchFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cPunchFX::cPunchFX()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/powerupfx", _$_8cPunchFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cPunchFX::~cPunchFX()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/powerupfx", reset__8cPunchFX);
#ifdef SKIP_ASM
void cPunchFX::reset()
{
    mActive = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/powerupfx", update__8cPunchFX);
#ifdef SKIP_ASM
static const float kPunchFXMaxOffset = 3.0f;
static const float kPunchFXMinSize = 15.0f;
static const float kPunchFXMaxSize = 30.0f;
static const float kPunchFXMaxOpacity = 0.9f;
static const float kPunchFXOffsetFromHandBone = 8.0f;

// While a punch may hit, puts the four sprites around the hand that throws it, larger and brighter the stronger it is.
void cPunchFX::update()
{
    int punching = 0.0f < PunchStrength;
    mActive = punching;
    if (!punching) {
        return;
    }
    int hand = LHandSkelIndex;
    int hitting = 0;
    int bodyAnim = mRiderAnim->getCurrentAnimID(0);
    int armAnim = mRiderAnim->getCurrentAnimID(1);
    if (mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Punch) {
        if (!mRiderAnim->getCurrentAnimSequence(1)->Events.isSet1(1)) {
            hitting = mRiderAnim->getCurrentAnimSequence(1)->Events.isSet1(0) != 0;
        }
    }
    if (bodyAnim == kAID_PunchTSCycle || (armAnim == kAID_PunchTS && hitting)) {
        if (IsRidingFakie) hand = LHandSkelIndex;
        else hand = RHandSkelIndex;
    } else if (bodyAnim == kAID_PunchHSCycle || (armAnim == kAID_PunchHS && hitting)) {
        if (IsRidingFakie) hand = RHandSkelIndex;
        else hand = LHandSkelIndex;
    } else {
        mActive = 0;
    }
    if (mActive) {
        t4Vector center = mAnimModel->getBonePosition(hand);
        t4MatrixVU handMatrix = mAnimModel->getSkelMatrices()[hand];
        handMatrix.row[3] = t4vect_Zero;
        center = center + handMatrix * t4Vector(kPunchFXOffsetFromHandBone, 0.0f, 0.0f, 0.0f);
        for (int i = 0; i < 4; i++) {
            float maxOffset = PunchStrength * kPunchFXMaxOffset;
            float maxSize = PunchStrength * (kPunchFXMaxSize - kPunchFXMinSize) + kPunchFXMinSize;
            float x = FXRand(-maxOffset, maxOffset);
            float y = FXRand(-maxOffset, maxOffset);
            float z = FXRand(-maxOffset, maxOffset);
            mSpritePos[i] = center + t4Vector(x, y, z, 0.0f);
            mSpriteSize[i] = FXRand(kPunchFXMinSize, maxSize);
            float shade = PunchStrength * kPunchFXMaxOpacity;
            shade *= FXRand();
            mSpriteColour[i] = tARGB(1.0f, shade, shade, shade);
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/powerupfx", render__8cPunchFX);
#ifdef SKIP_ASM
void cPunchFX::render()
{
    if (!mActive) {
        return;
    }
    GrMan->PushDrawState();
    GrMan->SetDefaultDrawState();
    GrMan->SetTexture(GrMan->getEffectTexMap(kEffectTex_PunchSpark), 0);
    GrMan->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 0);
    GrMan->SetPixelTest(GM_DEPTH_GREATER, GM_ATEST_NONE, 20);
    GrMan->SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    GrMan->SetDrawLayer(GM_DRAWLAYER_FX);
    GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE, 0);
    GrMan->SetDepthMask(1);
    for (int i = 0; i < 4; i++) {
        GrMan->DrawSprite(mSpritePos[i], t2Vector(mSpriteSize[i], mSpriteSize[i]), t2Vector(0.0f, 0.0f),
                          t2Vector(1.0f, 1.0f), mSpriteColour[i]);
    }
    GrMan->PopDrawState();
}
#endif
