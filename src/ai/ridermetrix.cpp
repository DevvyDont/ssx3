#include "common.h"
#include "ai/ai.h"
#include "ai/hudfx.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "animation/animsequencer.h"
#include "be/be.h"
#include "be/beintbagt.h"
#include "be/beintecon.h"
#include "be/beintnewrace.h"
#include "be/beintreward.h"
#include "be/beintstat.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "fe/ovstatehud.h"
#include "fe/messagecenter.h"
#include "libc.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "mem/memfill.h"
#include "pc_hook.h"
#include "replay/bxreplayframe.h"
#include "replay/replay.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "minmax.h"
#include "units.h"
#include "vu0.h"
#include "wscript/wscriptman.h"

const float kMaxTauntDist = 1000.0f;
const float kMaxHeadCheckDist = 1000.0f;

// How long an effect stays on the HUD, in seconds.
const float kTrickAnimInfiniteSec = -1.0f;
const float kTrickAnimNameSec = 3.0f;
const float kTrickAnimFragSec = 1.5f;
const float kTrickAnimDeathSec = 1.5f;
const float kTrickAnimLosePointsSec = 1.5f;
const float kTrickAnimEarnPointsSec = 2.5f;
const float kTrickAnimEarnBonusSec = 1.5f;
const float kTrickAnimCheckpointSec = 2.5f;
const float kTrickAnimSplitTimeSec = 5.0f;
const float kTrickAnimWipeoutRecoverSec = 1.5f;
const float kTrickAnimEarnMonsterTrickSec = 1.5f;
const float kCashOrPointAddedAnimSec = 0.7f;
const float kAnimEarnCashSecs = 2.5f;
const float kAnimMissionStartSecs = 1.0f;
const float kWrongWaySecs = 1.5f;

const float kTrickPowerToPointsScale = 10000.0f;
const float kPointsToTrickPower = 1.0f / 10000.0f;
const int kTrickPointsStep = 10;    // points are shown in tens

// What a mistake costs on the boost bar: a share of what is in it, and for a wipeout a share of the whole bar.
const float kTrickPowerResetPenalty = -0.7f;
const float kTrickPowerAutoResetPenalty = -0.1f;
const float kTrickPowerWipeoutPenalty = -0.25f;
const float kTrickPowerWipeoutRecover = 0.1f;

const float kComboResetDelaySec = 1.5f;
const float kMinimumComboMultiplier = 0.5f;
const float kMaximumComboMultiplier = 2.0f;

//100%
INCLUDE_ASM("ai/ridermetrix", checkForProximityAction__6cRider);
#ifdef SKIP_ASM
/** Once a second, may make the rider look round for somebody near: a taunt at a rival, or a turn of the head. */
void cRider::checkForProximityAction()
{
    const float kMinProximityActionDelay = 1.0f;

    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) != kANCAT_None) {
        ProximityActionDelay = 0.0f;
        return;
    }
    ProximityActionDelay += kUpdateTime;
    if (ProximityActionDelay < kMinProximityActionDelay)
        return;

    float frontHeading = ATan2F(getFront().y, getFront().x);

    if ((int)(AIrand() % 100) < 90) {
        float tauntAng = deg2rad(60.0f);
        float bwdTauntAng = deg2rad(135.0f);
        for (int i = 0; i < 6; i++) {
            if (mRelations[i].mValid && mRelations[i].mAggressive) {
                if (mRelations[i].LastTauntTick + 600 <= AITick()) {
                    float del = minradian(mRelations[i].mAngle - frontHeading);
                    if (mRelations[i].mDistance < kMaxTauntDist && AbsF(del) > tauntAng) {
                        mRelations[i].LastTauntTick = AITick();
                        mRiderAnim->GraftMask = mUpperBodyBoneMask;
                        if (AbsF(del) > bwdTauntAng)
                            mRiderAnim->play(kAID_TauntBwd, false, -1.0f);
                        else if ((del < 0.0f) == IsRidingFakie)
                            mRiderAnim->play(kAID_TauntHS, false, -1.0f);
                        else
                            mRiderAnim->play(kAID_TauntTS, false, -1.0f);
                        mRiderAnim->GraftMask = -1;
                        return;
                    }
                }
            }
        }
    }

    if ((int)(AIrand() % 100) < 100) {
        float headCheckAng = deg2rad(120.0f);
        for (int i = 0; i < 6; i++) {
            if (mRelations[i].mValid) {
                float del = minradian(mRelations[i].mAngle - frontHeading);
                if (mRelations[i].mDistance < kMaxHeadCheckDist && AbsF(del) > headCheckAng) {
                    mRiderAnim->GraftMask = mHeadBoneMask;
                    if ((del < 0.0f) == IsRidingFakie)
                        mRiderAnim->play(kAID_HeadCheckHS, false, -1.0f);
                    else
                        mRiderAnim->play(kAID_HeadCheckTS, false, -1.0f);
                    mRiderAnim->GraftMask = -1;
                    return;
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRider_checkForReset);
#ifdef SKIP_ASM
/** Puts the rider into the reset state when the player asks for it or the game wants it. */
bool cRider::checkForReset(bool isResetInput, eAutoReset forceAutoReset)
{
    PC_HOOK(freeroam_reset, this, &isResetInput); // PC: online Free Ride's finish-zone reset (pc/net/freeride.cpp)
    if (isResetInput || forceAutoReset != eAR_None) {
        mPowerUpBoostTimer = 0.0f;
        mPowerUpTrickTimer = 0.0f;
        if (forceAutoReset == eAR_ResetSurface || forceAutoReset == eAR_Scripted)
            mMetrix->evAutoResetSurface();
        mRiderHandler->IsAutoReset = forceAutoReset != eAR_None;
        setControlState(CS_Reset);
        setMotionState(MS_Static);
        cAudioInterface::bxAudio()->PlayerResetEvent(this);
        SSXApp->Game->Replay->eventReset(mAIIndex);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", checkForBoardPress__6cRiderf);
#ifdef SKIP_ASM
/** Leans onto the board's nose (boardPress above 0) or its tail, unless the rider slides sideways or backwards. */
bool cRider::checkForBoardPress(float boardPress)
{
    if (boardPress == 0.0f)
        return false;
    if (RailslideMode == kRSM_FS || RailslideMode == kRSM_BS)
        return false;
    if (getMotionState() == MS_Ground && Vec4Dot(mVelocity, mGroundForward) < 0.0f)
        return false;
    if (boardPress > 0.0f) {
        mRiderAnim->play(kAID_NoseInto, false, -1.0f);
        PressMode = kPM_Nose;
    } else {
        mRiderAnim->play(kAID_TailInto, false, -1.0f);
        PressMode = kPM_Tail;
    }
    setControlState(CS_BoardPress);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", checkForPrewind__6cRiderbT1);
#ifdef SKIP_ASM
/** Winds up for a jump. A button held since before the rider could jump counts once; it must be let go after that. */
bool cRider::checkForPrewind(bool isJumpHeld, bool isJumpPressed)
{
    if (isJumpPressed)
        mRiderHandler->setCheatInput(cCheatFX::kCheatInput_Jump);
    if ((JumpHeldSec == 0.0f && isJumpHeld) || isJumpPressed) {
        if (getControlState() == CS_BoardPress)
            mRiderHandler->forceExit();
        setControlState(CS_Prewind);
        return true;
    }
    JumpHeldSec = 1.0f;
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", checkForFinishLine__6cRider);
#ifdef SKIP_ASM
/** Hands the rider over to the finish-line control once the race is over for it. */
bool cRider::checkForFinishLine()
{
    if (mFinishTime >= 0.0f) {
        setControlState(CS_FinishLine);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", checkForPunch__6cRiderbT1);
#ifdef SKIP_ASM
/**
 * Punches to the left or the right, or blocks with both. A button held on goes from the swing into a cycle.
 * @return true while a punch or a block plays
 */
bool cRider::checkForPunch(bool isLeft, bool isRight)
{
    const int kEventStart = 0;
    const int kEventEnd = 1;
    const int kEventHold = 2;

    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Block) {
        if (isLeft && isRight) {
            if (mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventJustSet(kEventHold)) {
                mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->TimeScale = 0.0f;
                mRiderAnim->GraftMask = mUpperBodyBoneMask;
                mRiderAnim->play(kAID_BlockCycle, false, -1.0f);
                float curWeight = mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->CurrentWeight;
                float targWeight = mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->TargetWeight;
                float weightTimer = mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->WeightTimer;
                mRiderAnim->getCurrentAnimSequence(kSEQR_GraftCycle)->setWeight(curWeight);
                if (weightTimer != 0.0f)
                    mRiderAnim->getCurrentAnimSequence(kSEQR_GraftCycle)->fadeWeight(targWeight, weightTimer);
                mRiderAnim->GraftMask = -1;
            }
        } else {
            mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->TimeScale = 1.0f;
            mRiderAnim->blendOutAll(kSEQR_GraftCycle, 0.1f);
        }
    }

    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Punch) {
        int curID = mRiderAnim->getCurrentAnimID(kSEQR_Graft);
        bool isCurLeft = IsRidingFakie ? curID == kAID_PunchTS : curID == kAID_PunchHS;
        if ((isLeft && !isRight && isCurLeft) || (!isLeft && isRight && !isCurLeft)) {
            if (mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventJustSet(kEventHold)) {
                mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->TimeScale = 0.0f;
                mRiderAnim->GraftMask = mUpperBodyBoneMask;
                if (curID == kAID_PunchTS)
                    mRiderAnim->play(kAID_PunchTSCycle, false, -1.0f);
                else
                    mRiderAnim->play(kAID_PunchHSCycle, false, -1.0f);
                mRiderAnim->GraftMask = -1;
            }
            if (mRiderAnim->getCurrentAnimCategory(kSEQR_GraftCycle) == kANCAT_Punch) {
                const float kMaxPunchWindupSec = 1.5f;
                PunchStrength =
                        rateslide(PunchStrength, 1.0f, mTimeScale * (kUpdateTime * (1.0f / kMaxPunchWindupSec)));
                mRiderAnim->getCurrentAnimSequence(kSEQR_GraftCycle)->setWeight(PunchStrength);
            }
            if (isCurLeft)
                PunchVect = Vec4Scale(getSide(), -1.0f);
            else
                PunchVect = getSide();
        } else {
            mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->TimeScale = 1.0f;
            mRiderAnim->blendOutAll(kSEQR_GraftCycle, 0.1f);
        }
    }

    if (isLeft && isRight) {
        if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Punch &&
            mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventSet(kEventStart) &&
            !mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventSet(kEventEnd))
            return true;
        if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Block &&
            !mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventSet(kEventEnd))
            return true;
        mRiderAnim->GraftMask = mUpperBodyBoneMask;
        mRiderAnim->play(kAID_Block, true, -1.0f);
        mRiderAnim->GraftMask = -1;
        PunchStrength = 0.0f;
    } else if (isLeft || isRight) {
        if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Block &&
            mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventSet(kEventStart) &&
            !mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventSet(kEventEnd))
            return true;
        if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Punch &&
            !mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventSet(kEventEnd))
            return true;
        int desID;
        if (isLeft) {
            desID = IsRidingFakie ? kAID_PunchTS : kAID_PunchHS;
            PunchVect = Vec4Scale(getSide(), -1.0f);
        } else {
            PunchVect = getSide();
            desID = IsRidingFakie ? kAID_PunchHS : kAID_PunchTS;
        }
        mRiderAnim->GraftMask = mUpperBodyBoneMask;
        mRiderAnim->play(desID, true, -1.0f);
        mRiderAnim->GraftMask = -1;
        PunchStrength = 0.0f;
    }

    return mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Block ||
           mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Punch;
}
#endif

/** Nothing left of it in the retail game. */
void cRider::verifyRailslideModeDEBUG()
{
}

//100%
INCLUDE_ASM("ai/ridermetrix", gGetGrabName);
#ifdef SKIP_ASM
/** @param grabID  an eTrickNameGrab */
const char* gGetGrabName(int grabID)
{
    return gStrTrickNameGrab[grabID];
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", gGenTrickName);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/** Writes a trick's name, word by word. Retail never looks at bufSize. */
void gGenTrickName(char* destBuf, const tTrickNameDef* name, int bufSize)
{
    const char* word;
    word = gStrTrickNameRail[name->rail];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameRailspin[name->railSpin];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameTakeoff[name->takeoff];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameOrient[name->orient];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameSpin[name->spin];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameReps[name->reps];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameFlip[name->flip];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameSpecial[name->special];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNamePostspin[name->postSpin];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameGrab[name->grab];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameTolate[name->toLate];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameGrab[name->lateGrab];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameUberGrind[name->uberGrind];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameHandplant[name->handplant];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNamePress[name->press];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameLand[name->land];
    while (*word) *destBuf++ = *word++;
    word = gStrTrickNameMonster[name->monster];
    while (*word) *destBuf++ = *word++;
    *destBuf = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", gGenMonsterTrickReqName);
#ifdef SKIP_ASM
/** Writes what a monster trick asks for, as the plain trick's name: "" when there is no such monster trick. */
void gGenMonsterTrickReqName(char* destBuf, int mt, int bufSize)
{
    const tMonsterTrick* pMonster = gMonsterComboTable;
    for (int i = 0; i < kNumMonsterTricks; i++, pMonster++) {
        if (pMonster->id == mt) {
            tTrickNameDef tn;
            MEM_fill(&tn, 0, sizeof(tn));
            tn.orient = pMonster->reqOrient;
            tn.spin = pMonster->reqSpin;
            tn.reps = pMonster->reqReps;
            tn.flip = pMonster->reqFlip;
            tn.postSpin = pMonster->reqPostSpin;
            tn.grab = pMonster->reqGrab;
            tn.lateGrab = pMonster->reqLateGrab;
            if (tn.lateGrab != kTN_GRAB_NULL)
                tn.toLate = 1;
            gGenTrickName(destBuf, &tn, bufSize);
            return;
        }
    }
    destBuf[0] = 0;
}
#endif

#ifdef SKIP_ASM
/** A number as text, in a buffer the next call uses again. */
static inline const char* gGenIntStr(int num)
{
    sprintf(gGenIntStr_gQuickBuf, "%d", num);
    return gGenIntStr_gQuickBuf;
}

/** Points as the career's cash. */
static inline int gPointsToCash(int points)
{
    return MinOf(points / 500, 20);
}

/** Free ride in Conquer the Mountain pays cash instead of points. */
static inline bool gDoCashAward()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    return cBENewRaceInterface_newRace.getGameMode() == kGAMEMODE_FREERIDE &&
           cBENewRaceInterface_newRace.getGamePath() == kGAMEPATH_WORLDCIRCUIT;
}

/** Whole degrees, to the nearest half turn. */
static inline int gRound180(int ang)
{
    int over = ang % 180;
    if (over < -90)
        return ang - over - 180;
    if (over > 90)
        return ang - over + 180;
    return ang - over;
}

static inline bool gIsSameTrick(const tTrickNameDef* tn1, const tTrickNameDef* tn2)
{
    const unsigned char* p = (const unsigned char*)tn1;
    const unsigned char* q = (const unsigned char*)tn2;
    for (int size = sizeof(tTrickNameDef); size--; p++, q++) {
        if (*p != *q)
            return false;
    }
    return true;
}

#endif

//100%
INCLUDE_ASM("ai/ridermetrix", __6cHUDFX);
#ifdef SKIP_ASM
cHUDFX::cHUDFX()
{
    ID = kHFX_Null;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", update__6cHUDFX);
#ifdef SKIP_ASM
/** Ages the effect; one whose time is up frees its slot. */
void cHUDFX::update()
{
    if (ID != kHFX_Null && MaxDecay != -1.0f) {
        CurDecay += kUpdateTime;
        if (CurDecay >= MaxDecay)
            ID = kHFX_Null;
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cHUDFX_copyDispStr);
#ifdef SKIP_ASM
/** Copies the text, without a look at its length. A null pointer gives an empty text. */
void cHUDFX::copyDispStr(const char* s)
{
    char* d = DisplayStr;
    if (s) {
        while (*s)
            *d++ = *s++;
    }
    *d = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cHUDFX_set);
#ifdef SKIP_ASM
void cHUDFX::set(eHUDFXID id, const char* displayStr, float decayTime, int data)
{
    copyDispStr(displayStr);
    ID = id;
    MaxDecay = decayTime;
    Data = data;
    CurDecay = 0.0f;
    DisplayInt = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cHUDFX_set1);
#ifdef SKIP_ASM
void cHUDFX::set(eHUDFXID id, int displayInt, float decayTime, int data)
{
    copyDispStr(gGenIntStr(displayInt));
    DisplayInt = displayInt;
    ID = id;
    MaxDecay = decayTime;
    Data = data;
    CurDecay = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", setAsync__6cHUDFX8eHUDFXIDPCcfi);
#ifdef SKIP_ASM
void cHUDFX::setAsync(eHUDFXID id, const char* displayStr, float animPercent, int data)
{
    copyDispStr(displayStr);
    ID = id;
    Data = data;
    CurDecay = -animPercent;
    DisplayInt = 0;
    MaxDecay = -1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cHUDFX_setAsync);
#ifdef SKIP_ASM
void cHUDFX::setAsync(eHUDFXID id, int displayInt, float animPercent, int data)
{
    copyDispStr(gGenIntStr(displayInt));
    DisplayInt = displayInt;
    ID = id;
    Data = data;
    MaxDecay = -1.0f;
    CurDecay = -animPercent;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", __12cRiderMetrix);
#ifdef SKIP_ASM
cRiderMetrix::cRiderMetrix()
{
    Rider = 0;
    HUDfx = 0;
    NumHUDfx = 0;
    mPointsMultiplier = 1.0f;
    mPointsTotalInitial = 0;
    reset();
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", _$_12cRiderMetrix);
#ifdef SKIP_ASM
cRiderMetrix::~cRiderMetrix()
{
    if (HUDfx != 0)
        cMemMan_free(HUDfx);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", linkToRider__12cRiderMetrixP6cRider);
#ifdef SKIP_ASM
/** Gives the score its rider. Only a rider with a view on the screen gets HUD effects. */
void cRiderMetrix::linkToRider(cRider* rider)
{
    const int kNumHUDfx = 44;       // 34 with a slot of their own, 1 unused, 9 to share

    Rider = rider;
    if (Rider->mViewIndex >= 0) {
        NumHUDfx = kNumHUDfx;
        cHUDFX*& pHUDfx = HUDfx;
        pHUDfx = new ("cHUDFX", 0, 0) cHUDFX[kNumHUDfx];
        for (int currSlot = 0; currSlot < NumHUDfx; currSlot++)
            HUDfx[currSlot].setSlotID(currSlot);
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", resetHUDfx__12cRiderMetrix);
#ifdef SKIP_ASM
void cRiderMetrix::resetHUDfx()
{
    if (HUDfx) {
        for (int i = 0; i < NumHUDfx; i++)
            HUDfx[i].expire();
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_hasActiveHUDfx);
#ifdef SKIP_ASM
/** @param hudFXID  an eHUDFXID */
bool cRiderMetrix::hasActiveHUDfx(int hudFXID)
{
    if (HUDfx == 0)
        return false;
    if (IsActiveFXListCacheInvalid) {
        for (int currHUDfx = 0; currHUDfx < NumHUDfx; currHUDfx++) {
            int currHUDfxID = HUDfx[currHUDfx].getID();
            if (currHUDfxID == kHFX_Null)
                continue;
            int cacheIndexUnshifted = currHUDfxID & ~31;
            int cacheIndexShifted = cacheIndexUnshifted >> 5;
            ActiveFXListCache[cacheIndexShifted] |= 1 << (currHUDfxID - cacheIndexUnshifted);
        }
        IsActiveFXListCacheInvalid = false;
    }
    int cacheIndexUnshifted = hudFXID & ~31;
    int cacheIndexShifted = cacheIndexUnshifted >> 5;
    return (ActiveFXListCache[cacheIndexShifted] & (1 << (hudFXID - cacheIndexUnshifted))) != 0;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", writeToReplayFrame__12cRiderMetrixP14cBxReplayFrame);
#ifdef SKIP_ASM
void cRiderMetrix::writeToReplayFrame(cBxReplayFrame* data)
{
    data->write((const char*)static_cast<cRiderMetrixState*>(this), sizeof(cRiderMetrixState));
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", readFromReplayFrame__12cRiderMetrixP14cBxReplayFrame);
#ifdef SKIP_ASM
void cRiderMetrix::readFromReplayFrame(cBxReplayFrame* data)
{
    data->read((char*)static_cast<cRiderMetrixState*>(this), sizeof(cRiderMetrixState));
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", setInitialPointsTotal__12cRiderMetrixi);
#ifdef SKIP_ASM
/** Sets the points the run starts with, and moves the total with them. */
void cRiderMetrix::setInitialPointsTotal(int pointsTotal)
{
    int prevTotalInitial = mPointsTotalInitial;
    mPointsTotalInitial = pointsTotal;
    Totals.TotalPoints += pointsTotal - prevTotalInitial;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", reset__12cRiderMetrix);
#ifdef SKIP_ASM
void cRiderMetrix::reset()
{
    resetTotals();
    resetHUDfx();
    MEM_fill(TrickHistory, 0, sizeof(TrickHistory));
    TrickHistoryPtr = 0;
    resetCurTrick();
    resetComboChain();
    CurAvgSpeedCPS = 0.0f;
    ComboResetDelay = -1.0f;
    MEM_fill(ActiveFXListCache, 0, sizeof(ActiveFXListCache));
    IsActiveFXListCacheInvalid = true;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", resetTotals__12cRiderMetrix);
#ifdef SKIP_ASM
void cRiderMetrix::resetTotals()
{
    MEM_fill(&Totals, 0, sizeof(Totals));
    Totals.BestTrickPoints = -1;
    Totals.TotalPoints = mPointsTotalInitial;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", resetComboChain__12cRiderMetrix);
#ifdef SKIP_ASM
void cRiderMetrix::resetComboChain()
{
    removeHUDfx(kHFX_PotentialComboPoints);
    NumCombos = 0;
    ComboPoints = 0;
    ComboResetDelay = -1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", addToComboChain__12cRiderMetrixi);
#ifdef SKIP_ASM
/** Adds a trick to the combo chain: the longer the chain, the more it pays. */
void cRiderMetrix::addToComboChain(int points)
{
    if (points > 0) {
        NumCombos++;
        float pointMult = bracket(kMinimumComboMultiplier, ((float)NumCombos + 10.0f) * (1.0f / 20.0f),
                                  kMaximumComboMultiplier);
        ComboPoints += (int)(points * pointMult);
        ComboResetDelay = -1.0f;
        if (HUDfx) {
            int curPoints = 0;
            if (!HUDfx[kHFX_PotentialComboPoints].isExpired())
                curPoints = HUDfx[kHFX_PotentialComboPoints].getDisplayInt();
            HUDfx[kHFX_PotentialComboPoints].setAsync(kHFX_PotentialComboPoints, curPoints, 0.0f, NumCombos);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cancelComboChainReset__12cRiderMetrix);
#ifdef SKIP_ASM
void cRiderMetrix::cancelComboChainReset()
{
    ComboResetDelay = -1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", delayComboChainReset__12cRiderMetrixf);
#ifdef SKIP_ASM
void cRiderMetrix::delayComboChainReset(float delaySec)
{
    ComboResetDelay = MaxOf(ComboResetDelay, delaySec);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", earnComboChain__12cRiderMetrix);
#ifdef SKIP_ASM
/** Cashes in the combo chain, if it is one: two tricks or more. */
void cRiderMetrix::earnComboChain()
{
    if (NumCombos >= 2 && ComboPoints > 0) {
        Totals.TotalPoints += ComboPoints;
        Totals.NumComboChainLinks += NumCombos;
        if (Totals.BestComboPoints < ComboPoints)
            Totals.BestComboPoints = ComboPoints;
        if (NumCombos > Totals.LongestCombo)
            Totals.LongestCombo = NumCombos;
        if (!gDoCashAward()) {
            addHUDfx(kHFX_EarnComboPoints, ComboPoints, kTrickAnimEarnBonusSec, NumCombos);
            addHUDfx(kHFX_CashOrPointsAdded, ComboPoints, kCashOrPointAddedAnimSec, 0);
        } else {
            evAddCash(kRMCS_ComboBonus, gPointsToCash(ComboPoints));
        }
    }
    resetComboChain();
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", resetCurTrick__12cRiderMetrix);
#ifdef SKIP_ASM
void cRiderMetrix::resetCurTrick()
{
    CurTrickPower = 0.0f;
    CurTrickPointMult = 1.0f;
    CurTrickStylePower = 0.0f;
    InitTrickIsFakie = false;
    InitTrickIsPipe = false;
    InitTrickIsLateSpin = false;
    InitTrickRailslideMode = kRSM_None;
    InitTrickPressMode = kPM_None;
    CurTrickRailslideMode = kRSM_None;
    CurTrickRailslideDist = -1.0f;
    CurTrickPressMode = kPM_None;
    CurTrickPressSec = -1.0f;
    CurTrickAirSec = -1.0f;
    CurTrickSpinAng = 0.0f;
    CurTrickFlipAng = 0.0f;
    CurGrabPowerPerTick = 0.0f;
    CurGrabHoldSec = -1.0f;
    CurTrickTotalGrabHoldSec = 0.0f;
    CurTrickMaxGrabHoldSec = 0.0f;
    CurTrickNumGrabs = 0;
    CurTrickNumTweaks = 0;
    CurTrickNumUbers = 0;
    CurTrickNumSuperUbers = 0;
    CurTrickIsUber = false;
    CurTrickUberGrind = 0;
    CurTrickUberGrindHoldSec = -1.0f;
    CurTrickNumUberGrinds = 0;
    CurTrickHandplantHoldSec = -1.0f;
    CurTrickHandplant = kTN_HANDPLANT_NULL;
    CurTrickNumHandplants = 0;
    CurTrickBonusPoints = 0;
    CurTrickBigAirBonusLevel = 0;
    CurTrickLongGrabBonusLevel = 0;
    CurTrickLongPressBonusLevel = 0;
    CurTrickLongPlantBonusLevel = 0;
    CurTrickLongRailBonusLevel = 0;
    MEM_fill(CurTrickGrabList, 0, sizeof(CurTrickGrabList));
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", getCurTrickPower__C12cRiderMetrix);
#ifdef SKIP_ASM
float cRiderMetrix::getCurTrickPower() const
{
    return CurTrickPower;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", getCurTrickStyleSubPoints__C12cRiderMetrix);
#ifdef SKIP_ASM
int cRiderMetrix::getCurTrickStyleSubPoints() const
{
    int trickPoints = (int)(CurTrickStylePower * kTrickPowerToPointsScale + kTrickPointsStep / 2);
    return trickPoints - trickPoints % kTrickPointsStep;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", getCurTrickPoints__C12cRiderMetrix);
#ifdef SKIP_ASM
int cRiderMetrix::getCurTrickPoints() const
{
    int trickPoints = (int)(mPointsMultiplier * CurTrickPower * kTrickPowerToPointsScale + kTrickPointsStep / 2);
    return trickPoints - trickPoints % kTrickPointsStep;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", getCurTrickPointsWithMult__C12cRiderMetrix);
#ifdef SKIP_ASM
int cRiderMetrix::getCurTrickPointsWithMult() const
{
    int trickPoints = (int)(mPointsMultiplier * CurTrickPointMult * CurTrickPower * kTrickPowerToPointsScale +
                            kTrickPointsStep / 2);
    return trickPoints - trickPoints % kTrickPointsStep;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_removeHUDfx);
#ifdef SKIP_ASM
void cRiderMetrix::removeHUDfx(eHUDFXID hfx)
{
    if (HUDfx) {
        if (hfx < kHFX_UniqueFXNum) {
            HUDfx[hfx].expire();
        } else {
            for (int i = kHFX_UniqueFXNum + 1; i < NumHUDfx; i++) {
                if (HUDfx[i].getID() == hfx)
                    HUDfx[i].expire();
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_allocHUDfx);
#ifdef SKIP_ASM
/**
 * The slot for an effect: its own, else a free one, else one in use.
 *
 * On Tour calls the search below "oldest", but it takes the effect that has gone through the least of its time.
 */
int cRiderMetrix::allocHUDfx(eHUDFXID hfx)
{
    if (hfx < kHFX_UniqueFXNum)
        return hfx;
    float oldest = 1.0f;
    int candidate = -1;
    for (int i = kHFX_UniqueFXNum + 1; i < NumHUDfx; i++) {
        if (HUDfx[i].isExpired())
            return i;
        float tmp = HUDfx[i].getAnimPercent();
        if (tmp < oldest) {
            oldest = tmp;
            candidate = i;
        }
    }
    return candidate;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_addHUDfx);
#ifdef SKIP_ASM
/** Shows a text. @return the effect's slot, -1 for a rider without a HUD */
int cRiderMetrix::addHUDfx(eHUDFXID hfx, const char* displayStr, float decayTime, int data)
{
    if (HUDfx == 0)
        return -1;
    int slot = allocHUDfx(hfx);
    HUDfx[slot].set(hfx, displayStr, decayTime, data);
    return slot;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", addHUDfx__12cRiderMetrix8eHUDFXIDifi);
#ifdef SKIP_ASM
/** Shows a number. @return the effect's slot, -1 for a rider without a HUD */
int cRiderMetrix::addHUDfx(eHUDFXID hfx, int displayInt, float decayTime, int data)
{
    if (HUDfx == 0)
        return -1;
    int slot = allocHUDfx(hfx);
    HUDfx[slot].set(hfx, displayInt, decayTime, data);
    return slot;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", update__12cRiderMetrix);
#ifdef SKIP_ASM
void cRiderMetrix::update()
{
    const float speed = Vec4Length(Rider->mVelocity);
    const float dt = Rider->mTimeScale * kUpdateTime;

    if (ComboResetDelay >= 0.0f && Rider->getMotionState() == MS_Ground &&
        Rider->getControlState() != CS_BoardPress) {
        ComboResetDelay -= dt;
        if (ComboResetDelay <= 0.0f)
            earnComboChain();
    }

    if (CurTrickAirSec >= 0.0f) {
        CurTrickAirSec += dt;
        CurTrickBonusPoints += updateBonusLevelAndCalcPoints(CurTrickBigAirBonusLevel, CurTrickAirSec,
                                                             kBigAirBonusDB, kHFX_EarnAirTimePoints);
    }
    if (CurGrabHoldSec >= 0.0f) {
        CurGrabHoldSec += dt;
        CurTrickPower += CurGrabPowerPerTick;
        CurTrickBonusPoints += updateBonusLevelAndCalcPoints(CurTrickLongGrabBonusLevel, CurGrabHoldSec,
                                                             kLongGrabBonusDB, kHFX_EarnLongGrabPoints);
    }
    if (CurTrickRailslideDist >= 0.0f) {
        float railDist = speed * dt;
        CurTrickRailslideDist += railDist;
        CurTrickPower += railDist * (0.5f * kPointsToTrickPower);
        if (Rider->getUp().z < 0.0f)
            CurTrickStylePower += railDist * (2.0f * kPointsToTrickPower);
        CurTrickBonusPoints += updateBonusLevelAndCalcPoints(CurTrickLongRailBonusLevel, CurTrickRailslideDist,
                                                             kLongRailBonusDB, kHFX_EarnLongRailPoints);
    }
    if (CurTrickPressSec >= 0.0f) {
        CurTrickPressSec += dt;
        CurTrickPower += dt * (100.0f * kPointsToTrickPower);
        CurTrickBonusPoints += updateBonusLevelAndCalcPoints(CurTrickLongPressBonusLevel, CurTrickPressSec,
                                                             kLongPressBonusDB, kHFX_EarnLongPressPoints);
    }
    if (CurTrickUberGrindHoldSec >= 0.0f) {
        CurTrickUberGrindHoldSec += dt;
        CurTrickPower += dt * (500.0f * kPointsToTrickPower);
    }
    if (CurTrickHandplantHoldSec >= 0.0f) {
        CurTrickHandplantHoldSec += dt;
        CurTrickPower += dt * (500.0f * kPointsToTrickPower);
        CurTrickBonusPoints += updateBonusLevelAndCalcPoints(CurTrickLongPlantBonusLevel, CurTrickHandplantHoldSec,
                                                             kLongPlantBonusDB, kHFX_EarnLongHandplantPoints);
    }

    Totals.SumSpeedCPS += speed;
    Totals.SumTick += 1.0f;
    CurAvgSpeedCPS = CurAvgSpeedCPS * 0.9f + speed * 0.1f;
    if (CurAvgSpeedCPS > Totals.MaxAvgSpeedCPS)
        Totals.MaxAvgSpeedCPS = CurAvgSpeedCPS;
    if (speed > Totals.MaxSpeedCPS)
        Totals.MaxSpeedCPS = speed;

    updateStaticHUD();
    if (HUDfx) {
        for (int i = 0; i < NumHUDfx; i++)
            HUDfx[i].update();
    }
    memset(ActiveFXListCache, 0, sizeof(ActiveFXListCache));
    IsActiveFXListCacheInvalid = true;
    cAudioInterface::bxAudio()->SetCurTrickPower(Rider, CurTrickPower);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", updateStaticHUD__12cRiderMetrix);
#ifdef SKIP_ASM
extern const char str_STALLED[];
extern const char str_OFF_AXIS[];
extern const char str_INVERTED[];
extern const char str_LATE_SPIN[];
extern const char str_LATE_FLIP[];

/** Moves the effects that stay on the HUD: the trick's points, the style dial, the boost and uber bars, the totals. */
void cRiderMetrix::updateStaticHUD()
{
    if (HUDfx == 0)
        return;

    int curTrickPoints = getCurTrickPoints();
    if (curTrickPoints > 0) {
        addHUDfx(kHFX_PotentialPoints, curTrickPoints, kTrickAnimInfiniteSec, calcTrickLevel(curTrickPoints));
        cAudioInterface::bxAudio()->PointsEvent(Rider, curTrickPoints);
    }

    if (Rider->getControlState() == CS_Wipeout && Rider->mRiderHandler->canRecover())
        HUDfx[kHFX_WipeoutRecover].setAsync(kHFX_WipeoutRecover, 0,
                                            MinOf(Rider->mRiderHandler->RecoverPercent, 1.0f), 0);
    else
        removeHUDfx(kHFX_WipeoutRecover);

    // The style dial: where the stick points, where the spin goes, and what it is worth that they differ.
    removeHUDfx(kHFX_StyleZoneR);
    removeHUDfx(kHFX_StyleZoneUR);
    removeHUDfx(kHFX_StyleZoneU);
    removeHUDfx(kHFX_StyleZoneUL);
    removeHUDfx(kHFX_StyleZoneL);
    removeHUDfx(kHFX_StyleZoneDL);
    removeHUDfx(kHFX_StyleZoneD);
    removeHUDfx(kHFX_StyleZoneDR);
    if (Rider->getControlState() != CS_Prewind && Rider->getControlState() != CS_Spin) {
        removeHUDfx(kHFX_StyleMeter);
        removeHUDfx(kHFX_StylePointer);
        removeHUDfx(kHFX_StyleMultiplier);
        removeHUDfx(kHFX_StyleLabel);
    } else {
        bool isNullInputAng = false;
        float inputAng;
        if (Rider->getControlState() == CS_Prewind)
            inputAng = Rider->mRiderHandler->cPrewindControl::getFlipSpinInputAng(isNullInputAng);
        else
            inputAng = Rider->mRiderHandler->cSpinControl::getFlipSpinInputAng(isNullInputAng);

        if (isNullInputAng) {
            removeHUDfx(kHFX_StylePointer);
        } else {
            const float kStyleOscillationRate = deg2rad(6.0f);
            const float kStyleSlideRate = 2.0f * kUpdateTime;
            float p = inputAng * (0.5f / 3.1415927f) + fCos(AITick() * kStyleOscillationRate) * 0.03f;
            if (p < 0.0f)
                p += 1.0f;
            if (!HUDfx[kHFX_StylePointer].isExpired()) {
                float cp = HUDfx[kHFX_StylePointer].getAnimPercent();
                float dp = cp - p;
                if (dp > 0.5f) {
                    p = rateslide(cp - 1.0f, p, kStyleSlideRate);
                    if (p < 0.0f)
                        p += 1.0f;
                } else if (dp < -0.5f) {
                    p = rateslide(cp + 1.0f, p, kStyleSlideRate);
                    if (p > 1.0f)
                        p -= 1.0f;
                } else {
                    p = rateslide(cp, p, kStyleSlideRate);
                }
            }
            HUDfx[kHFX_StylePointer].setAsync(kHFX_StylePointer, 0, p, 0);
        }

        if (Rider->getControlState() == CS_Prewind) {
            if (isNullInputAng)
                removeHUDfx(kHFX_StyleMeter);
            else
                addHUDfx(kHFX_StyleMeter, 0, kTrickAnimInfiniteSec, 0);
        } else {
            bool isNullTrickAng = false;
            float trickAng = Rider->mRiderHandler->getFlipSpinAng(isNullTrickAng);
            if (isNullTrickAng) {
                removeHUDfx(kHFX_StyleMeter);
                removeHUDfx(kHFX_StylePointer);
                removeHUDfx(kHFX_StyleMultiplier);
                removeHUDfx(kHFX_StyleLabel);
            } else {
                addHUDfx(kHFX_StyleMeter, 0, kTrickAnimInfiniteSec, 0);

                eHUDFXID stallZone;
                eHUDFXID invertZone1 = kHFX_Null;
                eHUDFXID invertZone2 = kHFX_Null;
                eHUDFXID offAxisZone1 = kHFX_Null;
                eHUDFXID offAxisZone2 = kHFX_Null;
                if (AbsF(trickAng) > deg2rad(157.5f)) {
                    stallZone = kHFX_StyleZoneR;
                } else if (trickAng > deg2rad(112.5f)) {
                    stallZone = kHFX_StyleZoneDR;
                    invertZone1 = kHFX_StyleZoneDL;
                    invertZone2 = kHFX_StyleZoneD;
                    offAxisZone1 = kHFX_StyleZoneUR;
                    offAxisZone2 = kHFX_StyleZoneR;
                } else if (trickAng > deg2rad(67.5f)) {
                    stallZone = kHFX_StyleZoneD;
                } else if (trickAng > deg2rad(22.5f)) {
                    stallZone = kHFX_StyleZoneDL;
                    invertZone1 = kHFX_StyleZoneDR;
                    invertZone2 = kHFX_StyleZoneD;
                    offAxisZone1 = kHFX_StyleZoneUL;
                    offAxisZone2 = kHFX_StyleZoneL;
                } else if (trickAng < deg2rad(-112.5f)) {
                    stallZone = kHFX_StyleZoneUR;
                    invertZone1 = kHFX_StyleZoneUL;
                    invertZone2 = kHFX_StyleZoneU;
                    offAxisZone1 = kHFX_StyleZoneDR;
                    offAxisZone2 = kHFX_StyleZoneR;
                } else if (trickAng < deg2rad(-67.5f)) {
                    stallZone = kHFX_StyleZoneU;
                } else if (trickAng < deg2rad(-22.5f)) {
                    stallZone = kHFX_StyleZoneUL;
                    invertZone1 = kHFX_StyleZoneUR;
                    invertZone2 = kHFX_StyleZoneU;
                    offAxisZone1 = kHFX_StyleZoneDL;
                    offAxisZone2 = kHFX_StyleZoneL;
                } else {
                    stallZone = kHFX_StyleZoneL;
                }
                float invertScale = Rider->mRiderHandler->getInvertScale();
                float offAxisScale = Rider->mRiderHandler->getOffAxisScale();
                HUDfx[stallZone].setAsync(stallZone, 0, 1.0f, 0);
                if (invertZone1 != kHFX_Null)
                    HUDfx[invertZone1].setAsync(invertZone1, 0, invertScale, 1);
                if (invertZone2 != kHFX_Null)
                    HUDfx[invertZone2].setAsync(invertZone2, 0, invertScale, 1);
                if (offAxisZone1 != kHFX_Null)
                    HUDfx[offAxisZone1].setAsync(offAxisZone1, 0, offAxisScale, 2);
                if (offAxisZone2 != kHFX_Null)
                    HUDfx[offAxisZone2].setAsync(offAxisZone2, 0, offAxisScale, 2);

                int lastStyleType = keStyleType_None;
                if (!HUDfx[kHFX_StyleLabel].isExpired())
                    lastStyleType = HUDfx[kHFX_StyleLabel].getData();
                int currStyleType = keStyleType_None;
                if (!isNullInputAng) {
                    float delAng = minradian(trickAng - inputAng);
                    float fDelAng = AbsF(delAng);
                    float styleMult = 0.0f;
                    if (fDelAng > deg2rad(157.5f)) {
                        currStyleType = keStyleType_Stall;
                        addHUDfx(kHFX_StyleLabel, str_STALLED, kTrickAnimInfiniteSec, keStyleType_Stall);
                        if (AbsF(trickAng) > deg2rad(157.5f) || AbsF(trickAng) < deg2rad(22.5f))
                            styleMult = 1.0f;
                        else if (AbsF(trickAng) > deg2rad(67.5f) && AbsF(trickAng) < deg2rad(112.5f))
                            styleMult = 5.0f;
                        else
                            styleMult = 2.0f;
                    } else if (fDelAng > deg2rad(67.5f)) {
                        float delSign = delAng * trickAng;
                        if ((delSign > 0.0f && AbsF(trickAng) > deg2rad(90.0f)) ||
                            (delSign < 0.0f && AbsF(trickAng) < deg2rad(90.0f))) {
                            if (offAxisScale > 0.1f) {
                                currStyleType = keStyleType_OffAxis;
                                addHUDfx(kHFX_StyleLabel, str_OFF_AXIS, kTrickAnimInfiniteSec, keStyleType_OffAxis);
                                styleMult = 3.0f;
                            }
                        } else if (invertScale > 0.1f) {
                            currStyleType = keStyleType_Inverted;
                            addHUDfx(kHFX_StyleLabel, str_INVERTED, kTrickAnimInfiniteSec, keStyleType_Inverted);
                            styleMult = 2.0f;
                        }
                    } else if (fDelAng > deg2rad(22.5f)) {
                        float fInputAng = AbsF(inputAng);
                        if (fInputAng < deg2rad(45.0f) || fInputAng > deg2rad(135.0f)) {
                            currStyleType = keStyleType_LateSpin;
                            addHUDfx(kHFX_StyleLabel, str_LATE_SPIN, kTrickAnimInfiniteSec, keStyleType_LateSpin);
                            styleMult = 1.0f;
                        } else {
                            currStyleType = keStyleType_LateFlip;
                            addHUDfx(kHFX_StyleLabel, str_LATE_FLIP, kTrickAnimInfiniteSec, keStyleType_LateFlip);
                            styleMult = 2.0f;
                        }
                    }

                    if (styleMult == 0.0f) {
                        removeHUDfx(kHFX_StyleMultiplier);
                        removeHUDfx(kHFX_StyleLabel);
                    } else {
                        addHUDfx(kHFX_StyleMultiplier, (int)styleMult, kTrickAnimInfiniteSec, 0);
                        CurTrickStylePower += styleMult * (500.0f * kUpdateTime * kPointsToTrickPower);
                        if (currStyleType != lastStyleType) {
                            int stylePoints = getCurTrickStyleSubPoints();
                            int totalBonusPoints = CurTrickBonusPoints + stylePoints;
                            HUDfx[kHFX_PotentialBonusPoints].setAsync(kHFX_PotentialBonusPoints, totalBonusPoints, 0.0f,
                                                                      stylePoints);
                        }
                    }
                }
            }
        }
    }

    float pp;
    if (HUDfx[kHFX_PotentialPower].isExpired()) {
        pp = Rider->BoostPowerBar;
    } else {
        float currentPower = Rider->BoostPowerBar;
        float potentialPower;
        if (Rider->mBoostMode != kBOOST_Off)
            potentialPower = currentPower + CurTrickPower;
        else
            potentialPower = currentPower;
        pp = rateslide(HUDfx[kHFX_PotentialPower].getAnimPercent(),
                       MinOf(potentialPower, 1.0f), kUpdateTime);
    }
    float pc;
    if (HUDfx[kHFX_CurrentPower].isExpired())
        pc = Rider->BoostPowerBar;
    else
        pc = rateslide(HUDfx[kHFX_CurrentPower].getAnimPercent(), Rider->BoostPowerBar,
                       kUpdateTime);
    HUDfx[kHFX_PotentialPower].setAsync(kHFX_PotentialPower, 0, pp, 0);
    HUDfx[kHFX_CurrentPower].setAsync(kHFX_CurrentPower, 0, pc, 0);

    // The letters of the uber meter: those earned, then those the trick in progress would add.
    if (Rider->mUberLevel == eUS_None) {
        removeHUDfx(kHFX_BuildUber);
    } else {
        if (HUDfx[kHFX_BuildUber].isExpired())
            HUDfx[kHFX_BuildUber].setAsync(kHFX_BuildUber, 0, 0.0f, 0);
        const float kBuildUberSlideRate = 0.4f * kUpdateTime;
        int intData = MinOf(Rider->mUberLevel, eUS_SuperUberMax) - 1;
        float lastPercent = HUDfx[kHFX_BuildUber].getAnimPercent();
        float curPercent = rateslide(lastPercent, MinOf(intData * (1.0f / 9.0f), 1.0f), kBuildUberSlideRate);
        HUDfx[kHFX_BuildUber].setAsync(kHFX_BuildUber, 0, curPercent, intData);
    }
    int maxInAirUberShow = eUS_SuperUberMax - MinOf(Rider->mUberLevel, eUS_SuperUberMax);
    if ((CurTrickIsUber || CurTrickNumUbers != 0) && maxInAirUberShow > 0) {
        int numUbersInAir = CurTrickNumUbers;
        if (CurTrickIsUber)
            numUbersInAir++;
        if (maxInAirUberShow < numUbersInAir)
            numUbersInAir = maxInAirUberShow;
        if (HUDfx[kHFX_AirUber].isExpired()) {
            HUDfx[kHFX_AirUber].setAsync(kHFX_AirUber, 0, 0.0f, 0);
            cAudioInterface::bxAudio()->StartUberSpin(Rider);
        }
        float lastPercent = HUDfx[kHFX_AirUber].getAnimPercent();
        float curPercent = rateslide(lastPercent, MinOf(numUbersInAir * (1.0f / 9.0f), 1.0f), kUpdateTime);
        HUDfx[kHFX_AirUber].setAsync(kHFX_AirUber, 0, curPercent, numUbersInAir);
    } else {
        if (!HUDfx[kHFX_AirUber].isExpired())
            cAudioInterface::bxAudio()->EndUberSpin(Rider);
        removeHUDfx(kHFX_AirUber);
    }

    if (HUDfx[kHFX_UberState].isExpired()) {
        if (Rider->mUberTimer > 0.0f) {
            HUDfx[kHFX_UberState].setAsync(kHFX_UberState, 0, 0.0f, 0);
            cAudioInterface::bxAudio()->MaxPowerEvent(Rider);
        }
    } else {
        float pu = HUDfx[kHFX_UberState].CurDecay / HUDfx[kHFX_UberState].MaxDecay;
        if (pu == 1.0f && Rider->mUberTimer == 0.0f) {
            removeHUDfx(kHFX_UberState);
            cAudioInterface::bxAudio()->LoseMaxPowerEvent(Rider);
        } else {
            HUDfx[kHFX_UberState].setAsync(kHFX_UberState, 0,
                                           rateslide(pu, 1.0f - Rider->mUberTimer * (1.0f / 20.0f), kUpdateTime),
                                           MinOf(Rider->mUberLevel, eUS_UltraUber));
        }
    }

    HUDfx[kHFX_TotalPoints].setAsync(kHFX_TotalPoints, Totals.TotalPoints, 0.0f, 0);

    cHUDFX* comboFX = &HUDfx[kHFX_PotentialComboPoints];
    if (!comboFX->isExpired()) {
        int lastPoints = HUDfx[kHFX_PotentialComboPoints].getDisplayInt();
        float lastPct = HUDfx[kHFX_PotentialComboPoints].CurDecay / HUDfx[kHFX_PotentialComboPoints].MaxDecay;
        int curPoints = rateslide(lastPoints, ComboPoints, 70);
        comboFX->setAsync(kHFX_PotentialComboPoints, curPoints, rateslide(lastPct, 1.0f, kUpdateTime), NumCombos);
        // how much of its time the chain has left, in steps of 5
        if (ComboResetDelay < 0.0f)
            HUDfx[kHFX_PotentialComboPoints].setAdditionalData(4);
        else
            HUDfx[kHFX_PotentialComboPoints].setAdditionalData((int)(ComboResetDelay * 3.266667f));
    }

    int stylePoints = getCurTrickStyleSubPoints();
    cHUDFX* bonusFX = &HUDfx[kHFX_PotentialBonusPoints];
    int totalBonusPoints = CurTrickBonusPoints + stylePoints;
    if (!bonusFX->isExpired()) {
        int lastTrickBonusPoints =
            HUDfx[kHFX_PotentialBonusPoints].DisplayInt - HUDfx[kHFX_PotentialBonusPoints].Data;
        float curPct;
        if (lastTrickBonusPoints == CurTrickBonusPoints)
            curPct = rateslide(HUDfx[kHFX_PotentialBonusPoints].CurDecay / HUDfx[kHFX_PotentialBonusPoints].MaxDecay,
                               1.0f, kUpdateTime);
        else
            curPct = 0.0f;
        bonusFX->setAsync(kHFX_PotentialBonusPoints, totalBonusPoints, curPct, stylePoints);
    } else if (totalBonusPoints > 0) {
        bonusFX->setAsync(kHFX_PotentialBonusPoints, totalBonusPoints, 0.0f, stylePoints);
    }

    cBEEconInterface* intEcon = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
    int MoneyTotal = intEcon->getMoney1(Rider->getAIIndex());
    HUDfx[kHFX_TotalCash].setAsync(kHFX_TotalCash, MoneyTotal, 0.0f, 0);

    if (!HUDfx[kHFX_TrickMultiplier].isExpired()) {
        int multiplier = HUDfx[kHFX_TrickMultiplier].DisplayInt;
        float lastPct = HUDfx[kHFX_TrickMultiplier].CurDecay / HUDfx[kHFX_TrickMultiplier].MaxDecay;
        HUDfx[kHFX_TrickMultiplier].setAsync(kHFX_TrickMultiplier, multiplier, rateslide(lastPct, 1.0f, kUpdateTime),
                                             0);
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", addTrick__12cRiderMetrixPC13tTrickNameDefb);
#ifdef SKIP_ASM
/** Shows a trick's name and tells the world's scripts about it. */
void cRiderMetrix::addTrick(const tTrickNameDef* td, bool isRepeat)
{
    char tmpNameBuf[255];
    gGenTrickName(tmpNameBuf, td, sizeof(tmpNameBuf));
    addHUDfx(kHFX_TrickName, tmpNameBuf, kTrickAnimNameSec, isRepeat);
    cWScriptMan::TheWScriptMan->eventTrick(td);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_addGrab);
#ifdef SKIP_ASM
/** Notes a grab for the trick's name, which has room for three. The same grab twice in a row counts once. */
void cRiderMetrix::addGrab(int grabID)
{
    for (int i = 0; i < 3; i++) {
        if (CurTrickGrabList[i] == kTN_GRAB_NULL) {
            CurTrickGrabList[i] = grabID;
            break;
        }
        if (CurTrickGrabList[i] == grabID && i < 2 && CurTrickGrabList[i + 1] == kTN_GRAB_NULL) {
            CurTrickGrabList[i] = grabID;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", addToHistory__12cRiderMetrixPC13tTrickNameDef);
#ifdef SKIP_ASM
/**
 * Notes a trick and counts how often it was done of late. Tricks on or off a rail, a press or a handplant are never
 * repeats, nor are those whose name says too little: "???" and combo grabs.
 */
int cRiderMetrix::addToHistory(const tTrickNameDef* tn)
{
    if (InitTrickIsLateSpin || CurTrickRailslideMode != kRSM_None || CurTrickUberGrind != 0 ||
        CurTrickHandplant != kTN_HANDPLANT_NULL || CurTrickPressMode != kPM_None)
        return 0;

    int dupCount = 0;
    if (tn->lateGrab != kTN_GRAB_OVERFLOW && tn->special != kTN_SPECIAL_UNKNOWN) {
        for (int i = 0; i < kTrickHistorySize; i++) {
            if (gIsSameTrick(tn, &TrickHistory[i]))
                dupCount++;
        }
    }
    TrickHistory[TrickHistoryPtr] = *tn;
    TrickHistoryPtr++;
    TrickHistoryPtr %= kTrickHistorySize;
    return dupCount;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_updateBonusLevelAndCalcPoints);
#ifdef SKIP_ASM
/**
 * Pays the next step of a hold bonus once it is reached.
 * @return the points, 0 for none
 */
int cRiderMetrix::updateBonusLevelAndCalcPoints(int& curBonusLevel, float curMeasure, const tHoldBonusDB* pBonusDB,
                                                eHUDFXID hfxAdvance)
{
    float threshold = pBonusDB[curBonusLevel].minTarget;
    if (threshold < 0.0f)
        return 0;
    if (curMeasure >= threshold) {
        int pointsEarned = (int)(pBonusDB[curBonusLevel].points * mPointsMultiplier + 0.5f);
        curBonusLevel++;
        removeHUDfx(kHFX_EarnAirTimePoints);
        removeHUDfx(kHFX_EarnLongRailPoints);
        removeHUDfx(kHFX_EarnLongPressPoints);
        removeHUDfx(kHFX_EarnLongHandplantPoints);
        removeHUDfx(kHFX_EarnLongGrabPoints);
        addHUDfx(hfxAdvance, pointsEarned, kTrickAnimEarnBonusSec, (int)threshold);
        return pointsEarned;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", calcTrickLevel__C12cRiderMetrixi);
#ifdef SKIP_ASM
/** Rates a trick from 0 to 5: the colour its points are shown in, and tRiderStats::TricksAtLevel. */
int cRiderMetrix::calcTrickLevel(int trickPoints) const
{
    if (trickPoints < 1000)
        return 0;
    if (trickPoints < 2500)
        return 1;
    if (trickPoints < 4000)
        return 2;
    if (trickPoints < 7500)
        return 3;
    if (trickPoints < 11500)
        return 4;
    return 5;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evReset__12cRiderMetrixb);
#ifdef SKIP_ASM
float cRiderMetrix::evReset(bool isUserReset)
{
    Totals.TotalPointsLostToResets += losePoints();
    resetCurTrick();
    resetComboChain();
    Totals.NumResets++;
    if (!isUserReset)
        return Rider->BoostPowerBar * kTrickPowerAutoResetPenalty;
    return Rider->BoostPowerBar * kTrickPowerResetPenalty;
}
#endif

//99.38% - identical instructions; jal addend differs only because the
// callee sits at a different .text offset in our object than in the target
INCLUDE_ASM("ai/ridermetrix", evFinishRace__12cRiderMetrix);
#ifdef SKIP_ASM
float cRiderMetrix::evFinishRace()
{
    earnComboChain();
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evFrag__12cRiderMetrix);
#ifdef SKIP_ASM
/** The rider knocked another one down: a full boost bar. */
float cRiderMetrix::evFrag()
{
    Totals.NumFrags++;
    addHUDfx(kHFX_Frag, 0, kTrickAnimFragSec, 0);
    return 1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evCollectMultiplier__12cRiderMetrixf);
#ifdef SKIP_ASM
/** Only a rider with a HUD gets the multiplier: a computer rider's trick pays the same as before. */
float cRiderMetrix::evCollectMultiplier(float factor)
{
    Totals.NumMultipliers++;
    if (HUDfx && CurTrickPointMult < factor) {
        HUDfx[kHFX_TrickMultiplier].setAsync(kHFX_TrickMultiplier, (int)factor, 0.0f, 0);
        CurTrickPointMult = factor;
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evCheckpoint__12cRiderMetrixi);
#ifdef SKIP_ASM
/** @param sec  the time the checkpoint adds, if the game mode counts one */
float cRiderMetrix::evCheckpoint(int sec)
{
    if (Rider->isHuman()) {
        cGameModeMan* pGameModeMan = SSXApp->GameModeMan;
        if (pGameModeMan->riderCheckpointHit(Rider->getAIIndex(), sec)) {
            addHUDfx(kHFX_CheckpointTime, sec, kTrickAnimCheckpointSec, 0);
            bool isLocalHuman = Rider->mIsHuman && Rider->mIsLocal;
            if (isLocalHuman)
                cAudioInterface::bxAudio()->SpeakArcadeCheckpoint(Rider, 1);
        }
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evSplitTime__12cRiderMetrixi);
#ifdef SKIP_ASM
float cRiderMetrix::evSplitTime(int sec)
{
    addHUDfx(kHFX_SplitTime, sec, kTrickAnimSplitTimeSec, 0);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evSplitPoints__12cRiderMetrixi);
#ifdef SKIP_ASM
float cRiderMetrix::evSplitPoints(int points)
{
    addHUDfx(kHFX_SplitPoints, points, kTrickAnimSplitTimeSec, 0);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evAddPoints__12cRiderMetrixi);
#ifdef SKIP_ASM
/** Points that are not for a trick: a collected bonus. */
float cRiderMetrix::evAddPoints(int trickPoints)
{
    trickPoints = (int)(trickPoints * mPointsMultiplier + 0.5f);
    if (!gDoCashAward()) {
        addHUDfx(kHFX_EarnPoints, trickPoints, kTrickAnimEarnPointsSec, 0);
        addHUDfx(kHFX_CashOrPointsAdded, trickPoints, kCashOrPointAddedAnimSec, 0);
    } else {
        evAddCash(kRMCS_BonusCash, gPointsToCash(trickPoints));
    }
    Totals.TotalPoints += trickPoints;
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evGrabHold);
#ifdef SKIP_ASM
/** @param grabID  an eTrickNameGrab */
float cRiderMetrix::evGrabHold(int grabID)
{
    cBEBAGTInterface* pGrabs = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
    float fPerGrabPower = pGrabs->getGrabPoints(grabID) * kPointsToTrickPower;
    float fPerGrabTickPower = pGrabs->getGrabPointsPerSec(grabID) * (kUpdateTime * kPointsToTrickPower);
    CurTrickPower += fPerGrabPower;
    CurGrabPowerPerTick = fPerGrabTickPower;
    if (CurGrabHoldSec < 0.0f)
        CurGrabHoldSec = 0.0f;
    if (grabID > kTN_UBER_LISTHEAD)
        CurTrickIsUber = true;
    cancelComboChainReset();
    return 0.0f;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evReleaseGrab);
#ifdef SKIP_ASM
/** @param grabID  an eTrickNameGrab */
float cRiderMetrix::evReleaseGrab(int grabID)
{
    addGrab(grabID);
    if (grabID > kTN_UBER_LISTHEAD) {
        CurTrickNumUbers++;
        if (Rider->mUberLevel >= eUS_SuperUber)
            CurTrickNumSuperUbers++;
    } else if (grabID > kTN_TWEAK_LISTHEAD) {
        CurTrickNumTweaks++;
    } else {
        CurTrickNumGrabs++;
    }
    CurTrickTotalGrabHoldSec += CurGrabHoldSec;
    CurTrickMaxGrabHoldSec = MaxOf(CurGrabHoldSec, CurTrickMaxGrabHoldSec);
    CurGrabHoldSec = -1.0f;
    CurTrickIsUber = false;
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evSpin__12cRiderMetrixf);
#ifdef SKIP_ASM
/** @param rad  how far the trick has spun by now */
float cRiderMetrix::evSpin(float rad)
{
    const float kSpinTrickPowerFactor = 500.0f * kPointsToTrickPower / deg2rad(180.0f);
    CurTrickPower -= AbsF(CurTrickSpinAng) * kSpinTrickPowerFactor;
    CurTrickSpinAng = rad;
    CurTrickPower += AbsF(rad) * kSpinTrickPowerFactor;
    CurTrickPower = MaxOf(CurTrickPower, 0.0f);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evFlip__12cRiderMetrixf);
#ifdef SKIP_ASM
/** @param rad  how far the trick has flipped by now */
float cRiderMetrix::evFlip(float rad)
{
    const float kFlipTrickPowerFactor = 1800.0f * kPointsToTrickPower / deg2rad(360.0f);
    CurTrickPower -= AbsF(CurTrickFlipAng) * kFlipTrickPowerFactor;
    CurTrickFlipAng = rad;
    CurTrickPower += AbsF(rad) * kFlipTrickPowerFactor;
    CurTrickPower = MaxOf(CurTrickPower, 0.0f);
    return 0.0f;
}
#endif

//99.29%
INCLUDE_ASM("ai/ridermetrix", evRailSpin__12cRiderMetrixfi);
#ifdef SKIP_ASM
/** @param rad  how far the trick has spun by now */
float cRiderMetrix::evRailSpin(float rad, int rsm)
{
    CurTrickRailslideMode = rsm;
    return evSpin(rad);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evUberGrindStart__FPvii);
#ifdef SKIP_ASM
float cRiderMetrix::evUberGrindStart(int grindID, int rsm)
{
    InitTrickRailslideMode = rsm;
    CurTrickRailslideMode = rsm;
    CurTrickUberGrind = grindID;
    CurTrickUberGrindHoldSec = 0.0f;
    CurTrickIsUber = true;
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evUberGrindEnd__12cRiderMetrixi);
#ifdef SKIP_ASM
/** Earns the grind as a trick; the ride on the rail goes on as the next one. */
float cRiderMetrix::evUberGrindEnd(int rsm)
{
    float curDist = CurTrickRailslideDist;
    float curAir = CurTrickAirSec;
    CurTrickNumUbers++;
    CurTrickNumUberGrinds++;
    float powerUp = earnNameAndPoints(false, false, kRSM_None, kPM_None, false);
    resetCurTrick();
    InitTrickRailslideMode = rsm;
    CurTrickRailslideMode = rsm;
    CurTrickRailslideDist = curDist;
    CurTrickAirSec = curAir;
    return powerUp;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", evPressStart__12cRiderMetrixi);
#ifdef SKIP_ASM
float cRiderMetrix::evPressStart(int pressMode)
{
    InitTrickPressMode = pressMode;
    CurTrickPressMode = pressMode;
    CurTrickPressSec = MaxOf(CurTrickPressSec, 0.0f);
    cancelComboChainReset();
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evPressEnd__12cRiderMetrix);
#ifdef SKIP_ASM
/** Earns the press as a trick; a rail or a jump under it goes on as the next one. */
float cRiderMetrix::evPressEnd()
{
    float curDist = CurTrickRailslideDist;
    float airSec = CurTrickAirSec;
    int rsm = CurTrickRailslideMode;
    float powerUp = earnNameAndPoints(false, false, rsm, kPM_None, airSec >= 0.0f);
    resetCurTrick();
    InitTrickRailslideMode = rsm;
    CurTrickRailslideMode = rsm;
    CurTrickRailslideDist = curDist;
    CurTrickAirSec = airSec;
    return powerUp;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evPressPivot__12cRiderMetrixi);
#ifdef SKIP_ASM
/** From the nose to the tail or back: half a turn. */
float cRiderMetrix::evPressPivot(int pressMode)
{
    CurTrickPressMode = pressMode;
    return evSpin(CurTrickSpinAng + 3.1415927f);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", evWipeout__12cRiderMetrixb);
#ifdef SKIP_ASM
/** @param isFrag  another rider knocked this one down */
float cRiderMetrix::evWipeout(bool isFrag)
{
    if (isFrag) {
        Totals.NumDeaths++;
        addHUDfx(kHFX_Death, 0, kTrickAnimDeathSec, 0);
    } else {
        Totals.NumWipeouts++;
    }
    float powerLoss = 0.0f;
    Totals.TotalPointsLostToWipeouts += losePoints();
    if (getCurTrickPoints() > 0)
        powerLoss = kTrickPowerWipeoutPenalty;
    resetCurTrick();
    resetComboChain();
    return powerLoss;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evWipeoutRecover__12cRiderMetrixb);
#ifdef SKIP_ASM
/** @param isUserRecover  the player got the rider up, rather than time */
float cRiderMetrix::evWipeoutRecover(bool isUserRecover)
{
    float powerUp;
    if (isUserRecover) {
        addHUDfx(kHFX_EarnWipeoutRecover, 0, kTrickAnimWipeoutRecoverSec, 0);
        powerUp = kTrickPowerWipeoutRecover;
    } else {
        powerUp = 0.0f;
    }
    return powerUp;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evHandplantStart);
#ifdef SKIP_ASM
float cRiderMetrix::evHandplantStart(eTrickNameHandplant plant)
{
    CurTrickHandplant = plant;
    CurTrickHandplantHoldSec = 0.0f;
    CurTrickAirSec = -1.0f;
    CurTrickPower += 500.0f * kPointsToTrickPower;
    cancelComboChainReset();
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evHandplantEnd__12cRiderMetrix);
#ifdef SKIP_ASM
/** Earns the handplant as a trick; the jump off it is the next one. */
float cRiderMetrix::evHandplantEnd()
{
    CurTrickNumHandplants++;
    float powerUp = earnNameAndPoints(false, false, kRSM_None, kPM_None, true);
    resetCurTrick();
    CurTrickAirSec = 0.0f;
    return powerUp;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", evLateSpin__12cRiderMetrixb);
#ifdef SKIP_ASM
/** A new spin before landing: names the trick so far and starts the next name, but the points run on. */
float cRiderMetrix::evLateSpin(bool isFakieInit)
{
    earnName(false, false, kRSM_None, kPM_None);
    if (CurTrickPower > 0.0f) {
        InitTrickIsFakie = isFakieInit;
        CurTrickSpinAng = 0.0f;
        CurTrickFlipAng = 0.0f;
        InitTrickIsPipe = false;
        InitTrickRailslideMode = kRSM_None;
        InitTrickPressMode = kPM_None;
        CurGrabHoldSec = -1.0f;
        InitTrickIsLateSpin = true;
        MEM_fill(CurTrickGrabList, 0, sizeof(CurTrickGrabList));
    }
    cancelComboChainReset();
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evLand);
#ifdef SKIP_ASM
/** Earns the trick and starts the next one on what the rider landed on. An uber grind that is running goes on. */
float cRiderMetrix::evLand(bool isFakieLand, bool isPipeLand, int rsmLand, int pressLand)
{
    if (rsmLand != kRSM_None && CurTrickPower > 0.0f)
        CurTrickPower += 1300.0f * kPointsToTrickPower;
    int curGrind = CurTrickUberGrind;
    float powerUp = earnNameAndPoints(isFakieLand, isPipeLand, rsmLand, pressLand, false);
    resetCurTrick();
    InitTrickIsFakie = isFakieLand;
    InitTrickIsPipe = isPipeLand;
    InitTrickRailslideMode = rsmLand;
    InitTrickPressMode = pressLand;
    if (rsmLand != kRSM_None) {
        CurTrickRailslideMode = rsmLand;
        CurTrickRailslideDist = 0.0f;
    }
    if (pressLand != kPM_None) {
        CurTrickPressMode = pressLand;
        CurTrickPressSec = 0.0f;
    }
    if (curGrind != 0) {
        CurTrickUberGrind = curGrind;
        CurTrickUberGrindHoldSec = 0.0f;
        CurTrickIsUber = true;
    }
    return powerUp;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evTakeoff__12cRiderMetrixbT1);
#ifdef SKIP_ASM
/** Earns what the rider did on the ground or the rail and starts the jump. An uber grind runs on through a hop. */
float cRiderMetrix::evTakeoff(bool isFakieTakeoff, bool isPipeTakeoff)
{
    float powerUp = 0.0f;
    int curRSM = CurTrickRailslideMode;
    int curPM = CurTrickPressMode;
    if (CurTrickUberGrind != 0) {
        CurTrickSpinAng = 0.0f;
        CurTrickRailslideDist = -1.0f;
        CurTrickRailslideMode = kRSM_None;
    } else {
        powerUp = earnNameAndPoints(false, false, kRSM_None, kPM_None, true);
        resetCurTrick();
    }
    InitTrickRailslideMode = curRSM;
    InitTrickPressMode = curPM;
    InitTrickIsPipe = isPipeTakeoff;
    InitTrickIsFakie = isFakieTakeoff;
    CurTrickAirSec = 0.0f;
    return powerUp;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evAddCash__12cRiderMetrix22eRiderMetrixCashSourcei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/** Pays the rider and shows it. A replay that runs these events again does not pay twice. */
float cRiderMetrix::evAddCash(eRiderMetrixCashSource source, int money)
{
    if (PC_HOOK_HANDLED(freeroam_cash, source, money)) // PC: no money in a multi-rider free ride (pc/net)
        return 0.0f;
    if (money != 0 && !SSXApp->Game->Replay->isPlayback()) {
        cBERewardInterface* pRewardInt = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
        PC_HOOK(career_awards, Rider->getAIIndex(), 1); // PC: co-op: the rider's own career's award targets (pc/ctm)
        queueEarningsMessages(Rider->getAIIndex(), money);
        pRewardInt->awardUserCash(Rider->getAIIndex(), money);
        PC_HOOK(career_awards, Rider->getAIIndex(), 0);
        addHUDfx(kHFX_CashOrPointsAdded, money, kCashOrPointAddedAnimSec, 0);
        switch (source) {
        case kRMCS_Collectible:
            addHUDfx(kHFX_EarnCollectible, money, kTrickAnimEarnBonusSec, money);
            break;
        case kRMCS_BonusCash:
            addHUDfx(kHFX_EarnBonusCash, money, kAnimEarnCashSecs, 0);
            break;
        case kRMCS_TrickSuccess:
            addHUDfx(kHFX_EarnTrickPointCash, money, kAnimEarnCashSecs, 0);
            break;
        case kRMCS_ComboBonus:
            addHUDfx(kHFX_EarnComboCash, money, kAnimEarnCashSecs, NumCombos);
            break;
        case kRMCS_Mission: // evMissionSuccess shows it
            break;
        }
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evAutoResetSurface__12cRiderMetrix);
#ifdef SKIP_ASM
extern const char str_Wrong_Way[];

float cRiderMetrix::evAutoResetSurface()
{
    addHUDfx(kHFX_WrongWay, str_Wrong_Way, kWrongWaySecs, 0);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evDangerLevelChange__12cRiderMetrixi);
#ifdef SKIP_ASM
float cRiderMetrix::evDangerLevelChange(int newDangerLevel)
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evDangerFail__12cRiderMetrix);
#ifdef SKIP_ASM
float cRiderMetrix::evDangerFail()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evMissionStart__12cRiderMetrix);
#ifdef SKIP_ASM
float cRiderMetrix::evMissionStart()
{
    addHUDfx(kHFX_MissionStart, 0, kAnimMissionStartSecs, 0);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", evMissionSuccess__12cRiderMetrixi);
#ifdef SKIP_ASM
float cRiderMetrix::evMissionSuccess(int money)
{
    addHUDfx(kHFX_MissionSuccess, money, kTrickAnimEarnBonusSec, 0);
    evAddCash(kRMCS_Mission, money);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", earnName__12cRiderMetrixbT1ii);
#ifdef SKIP_ASM
/** Shows the name of the trick so far. Its points stay in progress, a monster trick's bonus with them. */
void cRiderMetrix::earnName(bool isFakieLand, bool isPipeLand, int rsmLand, int pressLand)
{
    tTrickNameDef tn;
    if (buildTrickName(tn, isFakieLand, isPipeLand, rsmLand, pressLand)) {
        int monsterPoints = checkForMonsterTrick(tn);
        if (monsterPoints > 0) {
            CurTrickPower += monsterPoints * kPointsToTrickPower;
            addHUDfx(kHFX_EarnMonsterTrick, monsterPoints, kTrickAnimEarnMonsterTrickSec, 0);
            cAudioInterface::bxAudio()->LandedMonsterCombo(Rider);
        }
        addTrick(&tn, addToHistory(&tn) > 0);
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", earnNameAndPoints__12cRiderMetrixbT1iiT1);
#ifdef SKIP_ASM
/**
 * Ends the trick in progress: names it, pays it, adds it to the totals and the combo chain. A trick done before pays
 * its points divided by how often.
 * @return what it adds to the boost bar
 */
float cRiderMetrix::earnNameAndPoints(bool isFakieLand, bool isPipeLand, int rsmLand, int pressLand, bool isTakeoff)
{
    removeHUDfx(kHFX_PotentialPoints);
    removeHUDfx(kHFX_PotentialBonusPoints);
    removeHUDfx(kHFX_TrickMultiplier);
    removeHUDfx(kHFX_EarnAirTimePoints);
    removeHUDfx(kHFX_EarnLongRailPoints);
    removeHUDfx(kHFX_EarnLongPressPoints);
    removeHUDfx(kHFX_EarnLongHandplantPoints);
    removeHUDfx(kHFX_EarnLongGrabPoints);
    if (SSXApp->Game->AI->isRaceFinished())
        return 0.0f;

    tTrickNameDef tn;
    bool shouldDisplay = buildTrickName(tn, isFakieLand, isPipeLand, rsmLand, pressLand);
    float powerUp = 0.0f;
    if (getCurTrickPoints() > 0) {
        int numRepeats = 0;
        if (shouldDisplay) {
            int monsterPoints = checkForMonsterTrick(tn);
            if (monsterPoints > 0) {
                CurTrickPower += monsterPoints * kPointsToTrickPower;
                addHUDfx(kHFX_EarnMonsterTrick, monsterPoints, kTrickAnimEarnMonsterTrickSec, 0);
                cAudioInterface::bxAudio()->LandedMonsterCombo(Rider);
            }
            numRepeats = addToHistory(&tn);
            addTrick(&tn, numRepeats > 0);
        }

        int trickPoints = getCurTrickPoints();
        int trickPointsWithMult = getCurTrickPointsWithMult();
        int trickLevel = calcTrickLevel(trickPoints);
        int stylePoints = getCurTrickStyleSubPoints();
        addToComboChain(trickPoints / (numRepeats + 1));
        powerUp = getCurTrickPower() / (float)(numRepeats + 1);
        trickPointsWithMult /= numRepeats + 1;
        trickPointsWithMult -= trickPointsWithMult % kTrickPointsStep;

        Totals.TotalPoints += trickPointsWithMult + stylePoints;
        Totals.TotalStylePoints += stylePoints;
        Totals.NumTricksLanded++;
        Totals.TricksAtLevel[trickLevel]++;
        if (Totals.BestTrickPoints < trickPoints) {
            Totals.BestTrickPoints = trickPoints;
            Totals.BestTrick = tn;
        }
        int spinDeg = gRound180((int)rad2deg(CurTrickSpinAng));
        int flipDeg = gRound180((int)rad2deg(CurTrickFlipAng));
        Totals.SpinDegs += abs(spinDeg);
        Totals.FlipDegs += abs(flipDeg);
        Totals.GrabTime += CurTrickTotalGrabHoldSec;
        Totals.NumGrabs += CurTrickNumGrabs;
        Totals.NumHandplants += CurTrickNumHandplants;
        if (CurTrickNumUbers > 0)
            cAudioInterface::bxAudio()->LandedUberTrick(Rider, CurTrickNumUbers, Totals.NumUberTricks);
        Totals.NumUberTricks += CurTrickNumUbers;
        Totals.NumSuperUberTricks += CurTrickNumSuperUbers;
        Totals.NumUberGrindTricks += CurTrickNumUberGrinds;
        Totals.BiggestAirTime = MaxOf(CurTrickAirSec, Totals.BiggestAirTime);
        Totals.BiggestGrabTime = MaxOf(CurTrickMaxGrabHoldSec, Totals.BiggestGrabTime);
        Totals.BiggestRailDist = MaxOf(CurTrickRailslideDist, Totals.BiggestRailDist);
        Totals.BiggestHandplantTime = MaxOf(CurTrickHandplantHoldSec, Totals.BiggestHandplantTime);
        Totals.TotalPoints += CurTrickBonusPoints;

        int pointsTotal = trickPointsWithMult + CurTrickBonusPoints + stylePoints;
        if (!gDoCashAward()) {
            if (numRepeats > 0)
                addHUDfx(kHFX_EarnRepeatPoints, pointsTotal, kTrickAnimEarnPointsSec, trickLevel);
            else
                addHUDfx(kHFX_EarnPoints, pointsTotal, kTrickAnimEarnPointsSec, trickLevel);
            addHUDfx(kHFX_CashOrPointsAdded, pointsTotal, kCashOrPointAddedAnimSec, 0);
        } else {
            evAddCash(kRMCS_TrickSuccess, gPointsToCash(pointsTotal));
        }
    }

    // The chain's clock starts on plain ground: not on a rail or a press, landed on or taken off from.
    if (!isTakeoff) {
        if (rsmLand != kRSM_None || pressLand != kPM_None)
            return powerUp;
    } else if (CurTrickRailslideMode != kRSM_None || CurTrickPressMode != kPM_None) {
        return powerUp;
    }
    if (CurTrickPower > 0.0f || ComboResetDelay < 0.0f)
        delayComboChainReset(kComboResetDelaySec);
    return powerUp;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", losePoints__12cRiderMetrix);
#ifdef SKIP_ASM
/**
 * Shows the points a wipeout or a reset takes: the trick in progress, the combo chain and the bonuses.
 * @return the trick's
 */
int cRiderMetrix::losePoints()
{
    int trickPoints = getCurTrickPoints();
    if (trickPoints > 0) {
        removeHUDfx(kHFX_PotentialPoints);
        addHUDfx(kHFX_LosePoints, trickPoints, kTrickAnimLosePointsSec, 0);
    }
    if (ComboPoints > 0) {
        removeHUDfx(kHFX_PotentialComboPoints);
        addHUDfx(kHFX_LoseComboBonusPoints, ComboPoints, kTrickAnimLosePointsSec, 0);
    }
    int totalBonusPoints = CurTrickBonusPoints + getCurTrickStyleSubPoints();
    if (totalBonusPoints > 0) {
        removeHUDfx(kHFX_PotentialBonusPoints);
        removeHUDfx(kHFX_EarnLongRailPoints);
        removeHUDfx(kHFX_EarnAirTimePoints);
        removeHUDfx(kHFX_EarnLongPressPoints);
        removeHUDfx(kHFX_EarnLongHandplantPoints);
        removeHUDfx(kHFX_EarnLongGrabPoints);
        addHUDfx(kHFX_LoseBonusPoints, totalBonusPoints, kTrickAnimLosePointsSec, 0);
    }
    removeHUDfx(kHFX_TrickMultiplier);
    return trickPoints;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", buildTrickName__12cRiderMetrixR13tTrickNameDefbT2ii);
#ifdef SKIP_ASM
/**
 * Finds the words for the trick in progress. An uber grind, a press and a slide have their own names; anything else is
 * a jump, and a spin and flip that go together may have one name for both.
 * @return false: it is no trick
 */
bool cRiderMetrix::buildTrickName(tTrickNameDef& tn, bool isFakieLand, bool isPipeLand, int rsmLand, int pressLand)
{
    MEM_fill(&tn, 0, sizeof(tn));

    if (CurTrickUberGrind != 0) {
        tn.rail = InitTrickRailslideMode;
        tn.uberGrind = CurTrickUberGrind;
        if (rsmLand != kRSM_None)
            tn.land = kTN_LAND_RAIL;
        return true;
    }

    if (InitTrickIsFakie)
        CurTrickSpinAng = -CurTrickSpinAng;
    if (CurTrickRailslideMode == kRSM_BS)
        CurTrickFlipAng = -CurTrickFlipAng;
    int spinDeg = gRound180((int)rad2deg(CurTrickSpinAng));
    int flipDeg = gRound180((int)rad2deg(CurTrickFlipAng));
    int numFlip = abs(flipDeg / 360);
    int numSpin = abs(spinDeg / 180);

    if (CurTrickPressMode != kPM_None) {
        if (numSpin >= 2) {
            int press;
            if (numSpin < 12)
                press = numSpin >= 6 ? kTN_PRESS_LIKE_BUTTER : kTN_PRESS_BUTTER;
            else
                press = kTN_PRESS_SWEET_BUTTER;
            tn.press = press;
        } else if (numSpin == 1 && CurTrickPressSec >= 3.0f) {
            int press;
            if (CurTrickPressMode == kPM_Nose) {
                if (CurTrickPressSec < 12.0f) {
                    if (CurTrickPressSec < 9.0f) {
                        if (CurTrickPressSec >= 6.0f)
                            press = kTN_PRESS_NOSE_MUFFIN;
                        else
                            press = kTN_PRESS_NOSE_BUTTER;
                    } else {
                        press = kTN_PRESS_NOSE_PRESSIDENT;
                    }
                } else {
                    press = kTN_PRESS_NOSE_BUDDHA;
                }
            } else {
                if (CurTrickPressSec < 12.0f) {
                    if (CurTrickPressSec < 9.0f) {
                        if (CurTrickPressSec >= 6.0f)
                            press = kTN_PRESS_TAIL_MUFFIN;
                        else
                            press = kTN_PRESS_TAIL_BUTTER;
                    } else {
                        press = kTN_PRESS_TAIL_PRESSIDENT;
                    }
                } else {
                    press = kTN_PRESS_TAIL_BUDDHA;
                }
            }
            tn.press = press;
        } else {
            if (CurTrickPressMode == kPM_Nose)
                tn.press = CurTrickRailslideMode != kRSM_None ? kTN_PRESS_NOSE_SLIDE : kTN_PRESS_NOSE;
            else
                tn.press = CurTrickRailslideMode == kRSM_None ? kTN_PRESS_TAIL : kTN_PRESS_TAIL_SLIDE;
            tn.railSpin = MinOf(numSpin, 10);
        }
        return true;
    }

    if (CurTrickRailslideMode != kRSM_None) {
        if (CurTrickRailslideDist <= 50.0f) {
            tn.rail = kTN_RAIL_BONK;
        } else {
            tn.rail = CurTrickRailslideMode;
            tn.railSpin = MinOf(numSpin, 10);
            if (Rider->IsGoofyStance) {
                if (CurTrickRailslideMode == kRSM_Riding)
                    tn.rail = kTN_RAIL_SWITCH_5050;
                else if (CurTrickRailslideMode == kRSM_Fakie)
                    tn.rail = kTN_RAIL_5050;
            }
        }
        return true;
    }

    // How many flips come with a turn and a half: if all do, it is a rodeo or a misty.
    int spSpin = numSpin;
    int spFlip = numFlip;
    int numFlipSpin = 0;
    while (numFlip > 0 && numSpin >= 3) {
        numFlip--;
        numSpin -= 3;
        numFlipSpin++;
    }
    numFlip = spFlip;
    numSpin = spSpin;

    if (spinDeg > 0 || numSpin >= 15)
        spSpin = numSpin + 14;
    if (flipDeg < 0 || numFlip >= 6)
        spFlip = numFlip + 5;

    int numGrab;
    for (numGrab = 0; numGrab < 3 && CurTrickGrabList[numGrab] != kTN_GRAB_NULL; numGrab++) {
    }

    if (InitTrickPressMode == kPM_Nose)
        tn.takeoff = kTN_TAKEOFF_NOSE_PRESS;
    else if (InitTrickPressMode == kPM_Tail)
        tn.takeoff = kTN_TAKEOFF_TAIL_PRESS;
    else if (InitTrickRailslideMode != kRSM_None) {
        if (InitTrickIsFakie)
            tn.takeoff = kTN_TAKEOFF_RAIL_SWITCH;
        else
            tn.takeoff = kTN_TAKEOFF_RAIL;
    } else if (InitTrickIsLateSpin)
        tn.takeoff = kTN_TAKEOFF_LATE;
    else if (InitTrickIsFakie)
        tn.takeoff = kTN_TAKEOFF_SWITCH;

    if (spSpin < 29 && spFlip < 11) {
        if (InitTrickIsPipe && isPipeLand)
            tn.special = gWallSpecial[spSpin][spFlip];
        else
            tn.special = gKickerSpecial[spSpin][spFlip];
    } else {
        MEM_fill(&tn, 0, sizeof(tn));
        tn.special = kTN_SPECIAL_UNKNOWN;
        return true;
    }

    if (tn.special == kTN_SPECIAL_NULL) {
        if (numSpin > 0) {
            if (spinDeg > 0)
                tn.orient = kTN_ORIENT_BS;
            else
                tn.orient = kTN_ORIENT_FS;
        }
        if (numFlip == 0)
            tn.spin = numSpin;
        tn.reps = numFlip;
        if (numFlip > 0) {
            if (numFlipSpin > 0 && numFlipSpin == numFlip) {
                if (CurTrickFlipAng > 0.0f)
                    tn.flip = kTN_FLIP_MISTY;
                else
                    tn.flip = kTN_FLIP_RODEO;
            } else {
                if (CurTrickFlipAng > 0.0f)
                    tn.flip = kTN_FLIP_FRONT;
                else
                    tn.flip = kTN_FLIP_BACK;
            }
        }
    }
    if (numFlip > 0 && numSpin != numFlip * 3 && numSpin < 15)
        tn.postSpin = numSpin;

    if (pressLand == kPM_Nose) {
        tn.land = kTN_LAND_NOSE_PRESS;
    } else if (pressLand == kPM_Tail) {
        tn.land = kTN_LAND_TAIL_PRESS;
    } else if (rsmLand != kRSM_None) {
        tn.land = kTN_LAND_RAIL;
    } else if (tn.special == kTN_SPECIAL_NULL && (numFlipSpin == 0 || tn.postSpin != 0)) {
        if (isFakieLand && !InitTrickIsFakie)
            tn.land = kTN_LAND_FAKIE;
        else if (numSpin == 0 && numFlip == 0 && numGrab > 0)
            tn.land = kTN_LAND_AIR;
    }

    if (numGrab > 0) {
        tn.grab = CurTrickGrabList[0];
        if (numGrab >= 2) {
            tn.toLate = 1;
            if (numGrab == 2)
                tn.lateGrab = CurTrickGrabList[1];
            else
                tn.lateGrab = kTN_GRAB_OVERFLOW;
        }
    }
    if (CurTrickHandplant != kTN_HANDPLANT_NULL)
        tn.handplant = CurTrickHandplant;

    return numFlip > 0 || numSpin > 0 || numGrab > 0 || CurTrickHandplant != kTN_HANDPLANT_NULL;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", checkForMonsterTrick__12cRiderMetrixR13tTrickNameDef);
#ifdef SKIP_ASM
/**
 * Gives a monster trick its own name in place of the plain one.
 * @return its bonus, 0 for any other trick
 */
int cRiderMetrix::checkForMonsterTrick(tTrickNameDef& tn)
{
    const tMonsterTrick* pMonster = gMonsterComboTable;
    for (int i = 0; i < kNumMonsterTricks; i++, pMonster++) {
        if (tn.orient != pMonster->reqOrient) continue;
        if (tn.spin != pMonster->reqSpin) continue;
        if (tn.reps != pMonster->reqReps) continue;
        if (tn.flip != pMonster->reqFlip) continue;
        if (tn.postSpin != pMonster->reqPostSpin) continue;
        if (tn.grab != pMonster->reqGrab) continue;
        if (tn.lateGrab != pMonster->reqLateGrab) continue;
        MEM_fill(&tn, 0, sizeof(tn));
        tn.monster = pMonster->id;
        return pMonster->points;
    }
    return 0;
}
#endif
