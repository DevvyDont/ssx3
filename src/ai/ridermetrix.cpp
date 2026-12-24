#include "pc_hook.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "animation/animsequencer.h"
#include "bx/math3d.h"
#include "ai/hudfx.h"
#include "ai/ridermetrix.h"
#include "ai/ai.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "units.h"
#include "replay/replay.h"
#include "wscript/wscriptman.h"
#include "bx/bxutil.h"
#include "bx/cubicspline.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "libc.h"
#include "be/beintnewrace.h"
#include "sound/ssxaudio.h"
#include "replay/bxreplayframe.h"
#include "object/being.h"
#include "be/be.h"
#include "be/beintbagt.h"
#include "be/beintecon.h"
#include "be/beintreward.h"
#include "be/beintstat.h"
#include "main/gamemode.h"
#include "fe/ovstatehud.h"
#include "sound/audiointerface.h"

#ifdef SKIP_ASM
extern "C" int cAudioInterface_bxAudio_2() __asm__("cAudioInterface_bxAudio");
static inline float Atan2_58B8(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f)
            a += 3.1415927f;
        else
            a -= 3.1415927f;
    }
    return a;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRider_checkForProximityAction);
#ifdef SKIP_ASM
// Wraps an angle into [-pi, pi).
static inline float Wrap_5D48(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

static inline t4Vector GetFront_5D48(cRider* rider)
{
    return rider->mMatrix.row[1];
}

/**
 * Once a second, may make the rider glance at a nearby rider (within 1000 units) that is out of view.
 *
 * An aggressive rival more than 60 degrees off the heading, not glanced at in the last 600 ticks, gets an
 * upper-body
 * look (one for behind); otherwise any rider more than 120 degrees off gets a head turn. The second random
 * test
 * (below 100 of 100) always passes.
 */
// Plays a glance animation towards a nearby rider (sRiderPair mDistance/mAngle).
void cRider::checkForProximityAction()
{
    if (mRiderAnim->getCurrentAnimCategory(1) != 0) {
        ProximityActionDelay = 0.0f;
        return;
    }
    ProximityActionDelay += 1.0f / 60.0f;
    if (ProximityActionDelay < 1.0f)
        return;

    float heading = Atan2_58B8(GetFront_5D48(this).y, GetFront_5D48(this).x);
    int i;

    if ((int)(AIrand() % 100) < 90) {
        float glance = deg2rad(60.0f);
        float behind = deg2rad(135.0f);
        for (i = 0; i < 6; i++) {
            if (mRelations[i].mValid != 0 && mRelations[i].mAggressive != 0) {
                if (mRelations[i].LastTauntTick + 600 <= AITick()) {
                    float diff = Wrap_5D48(mRelations[i].mAngle - heading);
                    if (mRelations[i].mDistance < 1000.0f) {
                        float ad = __builtin_fabsf(diff);
                        if (ad > glance) {
                            mRelations[i].LastTauntTick = AITick();
                            mRiderAnim->GraftMask = mUpperBodyBoneMask;
                            if (ad > behind) {
                                mRiderAnim->play(319, false, -1.0f);
                            } else {
                                int left = diff < 0.0f;
                                if (left == IsRidingFakie)
                                    mRiderAnim->play(321, false, -1.0f);
                                else
                                    mRiderAnim->play(320, false, -1.0f);
                            }
                            mRiderAnim->GraftMask = -1;
                            return;
                        }
                    }
                }
            }
        }
    }

    if ((int)(AIrand() % 100) < 100) {
        float wide = deg2rad(120.0f);
        for (i = 0; i < 6; i++) {
            if (mRelations[i].mValid != 0) {
                float diff = Wrap_5D48(mRelations[i].mAngle - heading);
                if (mRelations[i].mDistance < 1000.0f) {
                    if (__builtin_fabsf(diff) > wide) {
                        mRiderAnim->GraftMask = mHeadBoneMask;
                        int left = diff < 0.0f;
                        if (left == IsRidingFakie)
                            mRiderAnim->play(317, false, -1.0f);
                        else
                            mRiderAnim->play(316, false, -1.0f);
                        mRiderAnim->GraftMask = -1;
                        return;
                    }
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRider_checkForReset);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_PlayerResetEvent(int, void *);

/**
 * Resets the rider when the reset input is pressed or an automatic reset is forced.
 *
 * Clears the power-up timers, records an auto-reset metric for reset kinds 1 and 4, enters the reset motion
 * state
 * (3) and tells the sound system and the replay.
 *
 * @param isResetInput  nonzero when the player pressed reset
 * @param forceAutoReset  automatic reset kind, 0 for none (On Tour eAutoReset)
 * @return true when the rider resets
 */
bool cRider::checkForReset(int isResetInput, eAutoReset forceAutoReset)
{
    PC_HOOK(freeroam_reset, this, &isResetInput); // PC: online Free Ride's finish-zone reset (pc/net/freeride.cpp)
    if (isResetInput != 0 || forceAutoReset != eAR_None) {
        mPowerUpBoostTimer = 0.0f;
        mPowerUpTrickTimer = 0.0f;
        if (forceAutoReset == eAR_ResetSurface || forceAutoReset == eAR_Scripted)
            mMetrix->evAutoResetSurface();
        mRiderHandler->IsAutoReset = (forceAutoReset != eAR_None);
        setControlState(9);
        setMotionState(3);
        cSSXAudio_PlayerResetEvent(cAudioInterface_bxAudio_2(), ((char*)this));
        SSXApp->Game->Replay->eventReset(mAIIndex);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRider_checkForBoardPress);
#ifdef SKIP_ASM
// PORT: returns a value (target keeps the state in v1 across the call)

/**
 * Starts a board press from the press input.
 *
 * Nothing happens when @p dir is 0, while rail-sliding sideways (RailslideMode 3 or 4), or on the ground (motion state 0)
 * while moving backward (mVelocity . mGroundForward < 0). A positive input plays 0x18 and sets the press mode
 * (PressMode, +0x330; On Tour PressMode) to 1, a negative one plays 0x20 and sets 2; then control state 1
 * (cRider_setControlState__FPv).
 *
 * @param dir  the press input (On Tour boardPress): its sign picks the press
 * @return true when a press started
 */
bool cRider::checkForBoardPress(float dir)
{
    int st;
    if (dir == 0.0f) return false;
    if (RailslideMode == kRSM_FS || RailslideMode == kRSM_BS) return false;
    if (!getMotionState()) {
        if (Vec4Dot(*(&mVelocity), *(&mGroundForward)) < 0.0f) return false;
    }
    if (dir > 0.0f) {
        mRiderAnim->play(0x18, false, -1.0f);
        PressMode = 1;
    } else {
        mRiderAnim->play(0x20, false, -1.0f);
        PressMode = 2;
    }
    setControlState(1);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRider_checkForPrewind);
#ifdef SKIP_ASM
/**
 * Starts a prewind (the jump wind-up) from the jump button.
 *
 * A press sends cheat input 1 (cCheatFX_setCheatInput on the handler's +0xD20). On a press, or while the jump is held
 * and the timer at +0x360 (On Tour JumpHeldSec) is 0, it ends a board press (cBoardPressControl_forceExit on the
 * handler's +0x1D0, in control state 1) and sets control state 2. Otherwise it sets the timer to 1.0.
 *
 * @param isJumpHeld  nonzero while the jump button is held
 * @param isJumpPressed  nonzero on the frame the jump button is pressed
 * @return true when the prewind started
 */
bool cRider::checkForPrewind(bool isJumpHeld, bool isJumpPressed)
{
    if (isJumpPressed != 0)
        mRiderHandler->setCheatInput(1);
    if ((JumpHeldSec == 0.0f && isJumpHeld != 0) || isJumpPressed != 0) {
        if (getControlState() == CS_BoardPress)
            mRiderHandler->forceExit();
        setControlState(2);
        return true;
    }
    JumpHeldSec = 1.0f;
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRider_checkForFinishLine);
#ifdef SKIP_ASM
/**
 * Puts the rider into control state 10 once the value at +0x470 is not negative (cRider_setControlState).
 *
 * The control updates (cCruiseControl_update, cPrewindControl_update, cBumpControl_update, cBoardPressControl_update)
 * call it.
 *
 * @return true when the state was set
 */
bool cRider::checkForFinishLine()
{
    if (mFinishTime >= 0.0f) {
        setControlState(10);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRider_checkForPunch);
#ifdef SKIP_ASM
extern "C" int tEventFlags_isJustChanged(void* p, int i);
struct cAnimSequence;

static inline t4Vector GetSide_163B0(cRider* rider)
{
    return rider->mMatrix.row[0];
}

static inline int seqDone_163B0(tEventFlags* p)
{
    return p->isSet1(2) && tEventFlags_isJustChanged(p, 2);
}

/**
 * Starts or chains the rider's punch animations from the left and right punch inputs and aims the attack
 * sideways.
 *
 * One input starts a left or right punch (by stance); both start a two-handed one; repeats chain into
 * follow-up
 * punches once the current one is done. The attack blend eases toward 1 while a punch plays.
 *
 * @param isLeft  nonzero when the left punch input is down
 * @param isRight  nonzero when the right punch input is down
 * @return true while a punch animation is playing
 */
bool cRider::checkForPunch(bool isLeft, bool isRight)
{
    if (mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Block) {
        if (isLeft != 0 && isRight != 0) {
            if (seqDone_163B0(&mRiderAnim->getCurrentAnimSequence(1)->Events)) {
                mRiderAnim->getCurrentAnimSequence(1)->TimeScale = 0.0f;
                mRiderAnim->GraftMask = mUpperBodyBoneMask;
                mRiderAnim->play(325, false, -1.0f);
                float w = mRiderAnim->getCurrentAnimSequence(1)->CurrentWeight;
                float targWeight = mRiderAnim->getCurrentAnimSequence(1)->TargetWeight;
                float weightTimer = mRiderAnim->getCurrentAnimSequence(1)->WeightTimer;
                cAnimSequence* baseSeq = mRiderAnim->getCurrentAnimSequence(0);
                baseSeq->TargetWeight = w;
                baseSeq->CurrentWeight = w;
                if (weightTimer != 0.0f)
                    (mRiderAnim->getCurrentAnimSequence(0))->fadeWeight(targWeight,
                            weightTimer);
                mRiderAnim->GraftMask = -1;
            }
        } else {
            mRiderAnim->getCurrentAnimSequence(1)->TimeScale = 1.0f;
            mRiderAnim->blendOutAll(0, 0.1f);
        }
    }
    if (mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Punch) {
        int id = mRiderAnim->getCurrentAnimID(1);
        int match = IsRidingFakie ? id == kAID_PunchTS : id == kAID_PunchHS;
        if ((isLeft != 0 && isRight == 0 && match) || (isLeft == 0 && isRight != 0 && !match)) {
            if (seqDone_163B0(&mRiderAnim->getCurrentAnimSequence(1)->Events)) {
                mRiderAnim->getCurrentAnimSequence(1)->TimeScale = 0.0f;
                mRiderAnim->GraftMask = mUpperBodyBoneMask;
                if (id == kAID_PunchTS)
                    mRiderAnim->play(326, false, -1.0f);
                else
                    mRiderAnim->play(327, false, -1.0f);
                mRiderAnim->GraftMask = -1;
            }
            if (mRiderAnim->getCurrentAnimCategory(0) == kANCAT_Punch) {
                float blendStep = mTimeScale * 0.011111112f;
                float cur = PunchStrength;
                float newBlend = 1.0f;
                if (blendStep + 1.0f < cur)
                    newBlend = cur - blendStep;
                else if (cur < 1.0f - blendStep)
                    newBlend = cur + blendStep;
                PunchStrength = newBlend;
                cAnimSequence* baseSeq = mRiderAnim->getCurrentAnimSequence(0);
                baseSeq->CurrentWeight = baseSeq->TargetWeight = PunchStrength;
            }
            if (match)
                PunchVect = Vec4Scale(GetSide_163B0(this), -1.0f);
            else
                PunchVect = GetSide_163B0(this);
        } else {
            mRiderAnim->getCurrentAnimSequence(1)->TimeScale = 1.0f;
            mRiderAnim->blendOutAll(0, 0.1f);
        }
    }
    if (isLeft != 0 && isRight != 0) {
        if (mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Punch &&
            mRiderAnim->getCurrentAnimSequence(1)->Events.isSet1(0) != 0 &&
            mRiderAnim->getCurrentAnimSequence(1)->Events.isSet1(1) == 0)
            return true;
        if (mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Block &&
            mRiderAnim->getCurrentAnimSequence(1)->Events.isSet1(1) == 0)
            return true;
        mRiderAnim->GraftMask = mUpperBodyBoneMask;
        mRiderAnim->play(kAID_Block, true, -1.0f);
        mRiderAnim->GraftMask = -1;
        PunchStrength = 0.0f;
    } else if (isLeft != 0 || isRight != 0) {
        if (mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Block &&
            mRiderAnim->getCurrentAnimSequence(1)->Events.isSet1(0) != 0 &&
            mRiderAnim->getCurrentAnimSequence(1)->Events.isSet1(1) == 0)
            return true;
        if (mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Punch &&
            mRiderAnim->getCurrentAnimSequence(1)->Events.isSet1(1) == 0)
            return true;
        int anim;
        if (isLeft != 0) {
            anim = IsRidingFakie ? kAID_PunchTS : kAID_PunchHS;
            PunchVect = Vec4Scale(GetSide_163B0(this), -1.0f);
        } else {
            PunchVect = GetSide_163B0(this);
            anim = IsRidingFakie ? kAID_PunchHS : kAID_PunchTS;
        }
        mRiderAnim->GraftMask = mUpperBodyBoneMask;
        mRiderAnim->play(anim, true, -1.0f);
        mRiderAnim->GraftMask = -1;
        PunchStrength = 0.0f;
    }
    return mRiderAnim->getCurrentAnimCategory(
            1) == kANCAT_Block || mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Punch;
}
#endif

/**
 * Does nothing: an empty function that returns at once.
 *
 * cRider_doRailslideModeOrientation calls it with the rider as its last step; the C declares no parameters.
 */
extern "C" void cRider_verifyRailslideModeDEBUG(void) {
}

//100%
INCLUDE_ASM("ai/ridermetrix", gGetGrabName);
#ifdef SKIP_ASM
/**
 * Returns a grab's name text: entry @p grabIndex of the table gGrabNameTable ("", "Combo Grab ", "", "Indy ", "Method ", ...),
 * the table gGenTrickName builds trick names from.
 *
 * cFEStateUberTrick_onWidgetEvent and cFEStateUberTrick_updateTrickMenu use it.
 *
 * @param grabIndex  the table index
 * @return the name (as an int)
 */
extern "C" int gGetGrabName(int grabIndex) {
    return gGrabNameTable[grabIndex];
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", gGenTrickName);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

struct sTrickDesc {
    unsigned int f0 : 3;
    unsigned int f3 : 4;
    unsigned int f7 : 3;
    unsigned int f10 : 2;
    unsigned int f12 : 4;
    unsigned int f16 : 3;
    unsigned int f19 : 3;
    unsigned int f22 : 6;
    unsigned int f28 : 4;
    unsigned int f32 : 3;
    unsigned int f35 : 7;
    unsigned int f42 : 1;
    unsigned int f43 : 7;
    unsigned int f50 : 2;
    unsigned int f52 : 4;
    unsigned int f56 : 3;
    unsigned int f59 : 5;
};

extern char* D_0043CFB0[];
extern char* D_0043CFC8[];
extern char* D_0043CFE0[];
extern char* D_0043D0C0[];
extern char* D_004A0FF0[2];
extern char* D_0043D2B8[];
extern char* D_0043D2D0[];
extern char* D_0043D2E0[];
extern char* D_0043D100[];
extern char* D_0043D320[];

/**
 * Builds a trick's display name by joining the name pieces its descriptor's fields select from the trick-name
 * tables.
 *
 * There is no check on the output's length; the third argument is unused.
 *
 * @param out  receives the name
 * @param nameDef  the trick descriptor
 */
extern "C" void gGenTrickName(char* out, const sTrickDesc* nameDef, int)
{
    const char* part;
    part = gStrTrickNameRail[nameDef->f0];
    while (*part) *out++ = *part++;
    part = gStrTrickNameRailspin[nameDef->f3];
    while (*part) *out++ = *part++;
    part = gStrTrickNameTakeoff[nameDef->f7];
    while (*part) *out++ = *part++;
    part = gStrTrickNameOrient[nameDef->f10];
    while (*part) *out++ = *part++;
    part = gStrTrickNameSpin[nameDef->f12];
    while (*part) *out++ = *part++;
    part = D_0043CFB0[nameDef->f16];
    while (*part) *out++ = *part++;
    part = D_0043CFC8[nameDef->f19];
    while (*part) *out++ = *part++;
    part = D_0043CFE0[nameDef->f22];
    while (*part) *out++ = *part++;
    part = D_0043D0C0[nameDef->f28];
    while (*part) *out++ = *part++;
    part = ((char**)gGrabNameTable)[nameDef->f35];
    while (*part) *out++ = *part++;
    part = D_004A0FF0[nameDef->f42];
    while (*part) *out++ = *part++;
    part = ((char**)gGrabNameTable)[nameDef->f43];
    while (*part) *out++ = *part++;
    part = D_0043D2B8[nameDef->f32];
    while (*part) *out++ = *part++;
    part = D_0043D2D0[nameDef->f50];
    while (*part) *out++ = *part++;
    part = D_0043D2E0[nameDef->f52];
    while (*part) *out++ = *part++;
    part = D_0043D100[nameDef->f56];
    while (*part) *out++ = *part++;
    part = D_0043D320[nameDef->f59];
    while (*part) *out++ = *part++;
    *out = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", gGenMonsterTrickReqName);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* p, int c, int n);

// Packed trick id (64-bit EE `long` bitfields).
struct sTrickBits_6E10 {
    ulong pad0 : 10;
    ulong kind : 2;             // 10
    ulong dir : 4;              // 12
    ulong spin : 3;             // 16
    ulong flip : 3;             // 19
    ulong pad22 : 6;
    ulong grab : 4;             // 28
    ulong pad32 : 3;
    ulong mod : 7;              // 35
    ulong hasExtra : 1; // 42
    ulong extra : 7;            // 43
    ulong pad50 : 14;
};

union sTrickId_6E10 {
    sTrickBits_6E10 b;
    unsigned int w[2];
};



/**
 * Writes the name of the monster trick that a trick requires, or an empty string when it is not in the
 * 24-entry table.
 *
 * @param buf  receives the name
 * @param trick  the trick to look up
 * @param size  passed on to gGenTrickName (unused there)
 */
// Name of the monster trick required for `trick` (empty when it is not one).
extern "C" void gGenMonsterTrickReqName(char* buf, int trick, int size)
{
    tMonsterTrick* req = gMonsterComboTable;
    for (int i = 0; i < 0x18; i++, req++) {
        if (req->id == trick) {
            sTrickId_6E10 id;
            MEM_fill(&id, 0, 8);
            id.b.kind = req->reqOrient;
            id.b.dir = req->reqSpin;
            id.b.spin = req->reqReps;
            id.b.flip = req->reqFlip;
            id.b.grab = req->reqPostSpin;
            id.b.mod = req->reqGrab;
            id.b.extra = req->reqLateGrab;
            if (id.w[1] & 0x3F800) {  // extra != 0
                id.b.hasExtra = 1;
            }
            gGenTrickName(buf, (const sTrickDesc*)(&id), size);
            return;
        }
    }
    buf[0] = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cHUDFX_cHUDFX);
#ifdef SKIP_ASM
/**
 * Sets up a HUD effect slot as empty: its ID (+0) becomes 52, the value cHUDFX_update stores when an effect expires.
 *
 * The cRiderMetrix HUD slots are built with it (cRiderMetrix_linkToRider).
 *
 * @param hudFx  the effect slot
 * @return @p hudFx
 */
extern "C" int* cHUDFX_cHUDFX(int *hudFx) {
    *hudFx = 52;
    return hudFx;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cHUDFX_update);
#ifdef SKIP_ASM
/**
 * Ages a HUD effect slot and clears it when its display time runs out.
 *
 * An empty slot (ID +0x0 == 0x34) or one with no time limit (MaxDecay +0x4 == -1) is left alone. Otherwise CurDecay
 * (+0x8) grows by 1/60 and the slot becomes empty (ID 0x34) once it reaches MaxDecay. Called for each slot by
 * cRiderMetrix_update (the rider metrics update).
 */
void cHUDFX::update()
{
    if (ID != kHFX_Null) {
        float lim = MaxDecay;
        if (lim != -1.0f) {
            float curDecay = CurDecay + 1.0f / 60.0f;
            CurDecay = curDecay;
            if (lim <= curDecay)
                ID = 52;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cHUDFX_copyDispStr);
#ifdef SKIP_ASM
/**
 * Copies a HUD effect's display string into it, without a length check; null gives an empty string.
 *
 * @param str  the string, or 0 (On Tour s)
 */
void cHUDFX::copyDispStr(signed char *str)
{
    signed char *src = str;
    unsigned char *dst = (unsigned char*)(&DisplayStr[0]);
    if (src != 0) {
        while (*src != 0) {
            *dst = *src;
            src++;
            dst++;
        }
    }
    *dst = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cHUDFX_set);
#ifdef SKIP_ASM
/**
 * Starts a HUD effect showing a string.
 *
 * @param id  the effect (On Tour eHUDFXID)
 * @param displayStr  the text to show
 * @param decayTime  how long the effect lasts (On Tour decayTime)
 * @param data  the effect's data (On Tour data)
 */
void cHUDFX::set(int id, signed char *displayStr, float decayTime, int data)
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
/**
 * Starts a HUD effect showing a number, formatted with "%d" into a shared buffer.
 *
 * @param id  the effect (On Tour eHUDFXID)
 * @param displayInt  the number to show; also stored with the effect
 * @param fparg0  how long the effect lasts (On Tour decayTime)
 * @param data  the effect's data
 */
// Variant of cHUDFX_set that names the entry from a number (formatted into a shared buffer).
void cHUDFX::set1(int id, int displayInt, float fparg0, int data)
{
    sprintf((char*)gGenIntStr_gQuickBuf, "%d", displayInt);
    copyDispStr(gGenIntStr_gQuickBuf);
    DisplayInt = displayInt;
    ID = id;
    MaxDecay = fparg0;
    Data = data;
    CurDecay = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cHUDFX_setAsync1);
#ifdef SKIP_ASM
/**
 * Starts a HUD effect showing a text, timed by an animation position rather than a decay limit.
 *
 * Copies @p displayStr (cHUDFX_copyDispStr) and sets the ID (+0) to @p fxId, the data (+0xC) to @p data, the current
 * decay (+8) to -@p fparg0, the decay limit (+4) to -1 (no limit, so cHUDFX_update leaves it) and the number (+0x14) to
 * 0. The text counterpart of cHUDFX_setAsync; nothing in the build references it.
 *
 * @param fxId  the effect
 * @param displayStr  the text to show
 * @param data  the effect's data
 * @param fparg0  the animation position (stored negated)
 */
void cHUDFX::setAsync1(int fxId, signed char *displayStr, int data, float fparg0)
{
    copyDispStr(displayStr);
    ID = fxId;
    Data = data;
    CurDecay = -fparg0;
    MaxDecay = -1.0f;
    DisplayInt = 0;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cHUDFX_setAsync);
#ifdef SKIP_ASM
/**
 * Starts a HUD effect showing a number, timed by an animation position rather than a decay limit.
 *
 * Formats @p displayInt with "%d" into the shared buffer gGenIntStr_gQuickBuf and copies it as the text (cHUDFX_copyDispStr). Sets the
 * number (+0x14) to @p displayInt, the ID (+0) to @p fxId, the current decay (+8) to -@p fparg0, the data (+0xC) to
 * @p fxData and the decay limit (+4) to -1 (no limit). cRiderMetrix_updateStaticHUD, cRiderMetrix_evCollectMultiplier and
 * cRiderMetrix_addToComboChain use it.
 *
 * @param hudFx  the effect slot
 * @param fxId  the effect
 * @param displayInt  the number to show
 * @param fparg0  the animation position (stored negated)
 * @param fxData  the effect's data
 */
// Variant of cHUDFX_setAsync1 that names the entry from a number (formatted into a shared buffer).
void cHUDFX::setAsync(int fxId, int displayInt, float fparg0, int fxData)
{
    sprintf((char*)gGenIntStr_gQuickBuf, "%d", displayInt);
    copyDispStr(gGenIntStr_gQuickBuf);
    DisplayInt = displayInt;
    ID = fxId;
    CurDecay = -fparg0;
    Data = fxData;
    MaxDecay = -1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", __12cRiderMetrix);
#ifdef SKIP_ASM
/**
 * Constructs a rider's metrics with cleared counters and a multiplier of 1.0 (+0x1C4), then resets them.
 */
cRiderMetrix::cRiderMetrix()
{
    Rider = 0;
    HUDfx = 0;
    NumHUDfx = 0;
    mPointsTotalInitial = 0;
    mPointsMultiplier = 1.0f;
    reset();
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix__cRiderMetrix);
#ifdef SKIP_ASM
/**
 * Destroys a rider's metrics object: frees its HUD effect slots and, if asked, itself.
 *
 * Frees the HUDfx array (+0x1B0) with cMemMan_free when it was allocated, then the object with operator_delete when bit
 * 0 of @p flags is set. Called by _$_6cRider with 3.
 *
 * @param metrix  the metrics object (this)
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cRiderMetrix__cRiderMetrix(cRiderMetrix* metrix, int flags) {
    cHUDFX* hudFx = metrix->HUDfx;
    if (hudFx != 0) {
        cMemMan_free(hudFx);
    }
    if (flags & 1) {
        operator_delete((int*)metrix);
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_linkToRider);
#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }

// A cHUDFX built by its out-of-line constructor (cHUDFX_cHUDFX: a free slot, ID 0x34).
struct tHUDFXInit : cHUDFX
{
    tHUDFXInit() { cHUDFX_cHUDFX((int*)this); }
};

/**
 * Links the score object to its rider and, for a rider with a view, creates its HUD message bank.
 *
 * Stores @p rider in Rider. When the rider's mViewIndex is not negative it allocates 44 (0x2C) cHUDFX slots
 * of 0x9C bytes (tag "cHUDFX"), each constructed free (ID 0x34) with its index in SlotID, and stores the
 * array and the count in HUDfx / NumHUDfx. Other riders keep a null bank.
 *
 * @param rider  the owning rider
 */
void cRiderMetrix::linkToRider(cRider* rider)
{
    Rider = (cRider*)rider;
    if (rider->mViewIndex >= 0)
    {
        cHUDFX** slot = &HUDfx;
        NumHUDfx = 44;
        *slot = new (operator_new(44 * sizeof(cHUDFX), "cHUDFX", 0, 0)) tHUDFXInit[44];
        for (int i = 0; i < NumHUDfx; i++)
        {
            HUDfx[i].SlotID = i;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_resetHUDfx);
#ifdef SKIP_ASM
/**
 * Frees every slot of the HUD message bank (type 0x34), when the score object has a bank.
 */
void cRiderMetrix::resetHUDfx()
{
    if ((HUDfx) != 0)
    {
        for (int i = 0; i < NumHUDfx; i++)
        {
            HUDfx[i].ID = 52;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_hasActiveHUDfx);
#ifdef SKIP_ASM
static inline bool rmBitTest00117400(int* bits, int i)
{
    int mask = 1 << i;
    return (*(int*)((char*)bits + ((i & ~0x1F) >> 3)) & mask) != 0;
}

/**
 * Returns whether a HUD effect of @p type is active, rebuilding the 64-bit cache of active types first when it is
 * marked stale.
 *
 * Returns 0 without an effect list (+0x1B0). When the stale flag (+0x1C0) is set, sets the bit of every effect's type
 * (entries of 0x9C bytes, count at +0x1B4) except 52 (a free entry) in the cache (+0x1B8), then clears the flag.
 * cRiderMetrix_resetHUDfx clears the cache and marks it stale. Nothing in the source calls it.
 *
 * @param type  the HUD effect id
 * @return 1 when the type's bit is set, else 0
 */
int cRiderMetrix::hasActiveHUDfx(int type)
{
    if ((HUDfx) == 0)
        return 0;
    if (IsActiveFXListCacheInvalid)
    {
        for (int i = 0; i < NumHUDfx; i++)
        {
            int entryType = HUDfx[i].ID;
            if (entryType != kHFX_Null)
            {
                // ORIGINAL-PTR: a bit array addressed by byte offset: retail forms (bit & ~0x1F) >> 3 (and + sra 3)
                // and adds it to the array's address, where a word index would be sra 5 / sll 2.
                int off = (entryType & ~0x1F) >> 3;
                int* bitArray = ((int*)&ActiveFXListCache[0]);
                *(int*)((char*)bitArray + off) |= 1 << entryType;
            }
        }
        IsActiveFXListCacheInvalid = 0;
    }
    return rmBitTest00117400(((int*)&ActiveFXListCache[0]), type);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the rider metrix's first 428 bytes (0x1AC) into a replay frame through @p obj's virtual slot 1.
 *
 * cRiderHandler_writeToReplayFrame calls it for the rider's mMetrix.
 *
 * @param obj  the replay frame
 */
void cRiderMetrix::writeToReplayFrame(cBxReplayFrame* obj)
{
    obj->write((const char*)this, 428);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the rider metrix's first 428 bytes (0x1AC) back from a replay frame through @p obj's virtual slot 2.
 *
 * cRiderHandler_readFromReplayFrame calls it for the rider's mMetrix.
 *
 * @param obj  the replay frame
 */
void cRiderMetrix::readFromReplayFrame(cBxReplayFrame* obj)
{
    obj->read((char*)this, 428);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_setInitialPointsTotal);
#ifdef SKIP_ASM
/**
 * Sets the score a rider starts the run with, adjusting the current total by the difference.
 *
 * The starting total (+0x1C8, On Tour mPointsTotalInitial) becomes @p pointsTotal and Totals.TotalPoints (+0x198) moves by @p pointsTotal
 * minus the old starting total.
 *
 * @param pointsTotal  the new starting score (On Tour pointsTotal)
 */
void cRiderMetrix::setInitialPointsTotal(int pointsTotal)
{
    int delta = pointsTotal - mPointsTotalInitial;
    mPointsTotalInitial = pointsTotal;
    Totals.TotalPoints += delta;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_reset);
#ifdef SKIP_ASM
extern "C" void cRiderMetrix_resetTotals(cRiderMetrix* self);
extern "C" void MEM_fill(void* dst, int value, int size);
extern "C" void cRiderMetrix_resetCurTrick(cRiderMetrix* self);
extern "C" void cRiderMetrix_resetComboChain(cRiderMetrix* self);

/**
 * Resets the score object for a new run: totals, HUD messages, trick history, current trick and combo.
 *
 * Calls cRiderMetrix_resetTotals() and cRiderMetrix_resetHUDfx(), clears the repeat history (+0xA8, 0x50
 * bytes) and its cursor (+0xF8), calls cRiderMetrix_resetCurTrick() and cRiderMetrix_resetComboChain(), then
 * zeroes the smoothed speed (+0x1A8), suspends the combo clock (+0xA4 = -1), clears the renderer bits at
 * +0x1B8 / +0x1BC and sets +0x1C0 to 1.
 */
void cRiderMetrix::reset()
{
    resetTotals();
    resetHUDfx();
    MEM_fill(&TrickHistory[0], 0, 80);
    TrickHistoryPtr = 0;
    resetCurTrick();
    resetComboChain();
    CurAvgSpeedCPS = 0.0f;
    ComboResetDelay = -1.0f;
    MEM_fill(&ActiveFXListCache[0], 0, 8);
    IsActiveFXListCacheInvalid = 1;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_resetTotals);
#ifdef SKIP_ASM
/**
 * Resets the run statistics: zeroes +0xFC to +0x1A7 and restarts the total score from the starting total.
 *
 * Sets the best-trick points (+0x18C) to -1 and the total (+0x198) to the starting total at +0x1C8.
 */
void cRiderMetrix::resetTotals()
{
    MEM_fill(&Totals, 0, 172);
    Totals.BestTrickPoints = -1;
    Totals.TotalPoints = mPointsTotalInitial;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_resetComboChain);
#ifdef SKIP_ASM
extern "C" void cRiderMetrix_removeHUDfx(cRiderMetrix* self, int type);

/**
 * Ends the rider's trick combo chain and removes its HUD effect.
 *
 * Removes HUD effect 3 (the combo display that cRiderMetrix_addToComboChain() shows), zeroes the combo count (+0x9C) and combo
 * score (+0xA0), and sets the chain timer (+0xA4) back to -1.
 */
void cRiderMetrix::resetComboChain()
{
    removeHUDfx(3);
    NumCombos = 0;
    ComboPoints = 0;
    ComboResetDelay = -1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_addToComboChain);
#ifdef SKIP_ASM
static inline float rmClamp_117638(float v, float lo, float hi)
{
    if (v >= lo)
        return MinOf(v, hi);
    return lo;
}

static inline bool rmIsState_117638(cHUDFX* fx, int st)
{
    return fx->ID == st;
}

/**
 * Adds a trick's points to the combo chain.
 *
 * For @p points above 0: increments the combo count (NumCombos), adds points x clamp((count + 10) x 0.05, 0.5, 2) to
 * the combo points (ComboPoints), sets the reset delay (ComboResetDelay) to -1 and, with a HUD bank (HUDfx), updates
 * HUD effect 3 (cHUDFX_setAsync on HUDfx[3]) with its current DisplayInt (0 when that slot's ID is 52) and the new
 * count.
 *
 * @param points  the points earned
 */
void cRiderMetrix::addToComboChain(int points)
{
    if (points > 0)
    {
        int n = NumCombos + 1;
        NumCombos = n;
        float rawMult = ((float)n + 10.0f) * 0.05f;
        float k = rmClamp_117638(rawMult, 0.5f, 2.0f);
        ComboResetDelay = -1.0f;
        ComboPoints += (int)(points * k);
        cHUDFX* hudBank = HUDfx;
        if (hudBank != 0)
        {
            int curValue = 0;
            cHUDFX* hudSlot = &hudBank[3];
            if (!rmIsState_117638(hudSlot, 52))
                curValue = hudBank[3].DisplayInt;
            hudSlot->setAsync(3, curValue, 0.0f, n);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_cancelComboChainReset);
#ifdef SKIP_ASM
/**
 * Stops the combo-chain timer so the current combo cannot run out while a trick is held.
 *
 * Sets the combo reset delay (+0xA4) to -1.
 */
void cRiderMetrix::cancelComboChainReset()
{
    ComboResetDelay = -1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_delayComboChainReset);
#ifdef SKIP_ASM
/**
 * Gives the combo chain at least @p seconds before it resets.
 *
 * Combo reset delay (+0xA4) = max(itself, @p seconds).
 *
 * @param seconds  the minimum time left before the combo resets (On Tour delaySec)
 */
void cRiderMetrix::delayComboChainReset(float seconds)
{
    ComboResetDelay = MaxOf(ComboResetDelay, seconds);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_earnComboChain);
#ifdef SKIP_ASM
// Same function as cRiderMetrix_addHUDfx1(self, type, value, arg, duration): the float travels in $f12 either way,
// but the original prototype lists it before arg, which decides the argument evaluation order. The host passes the
// arguments in the definition's order.
#ifdef HOST
extern "C" void cRiderMetrix_addHUDfx1(void* self, int type, int value, int arg, float duration);
static inline void cRiderMetrix_addHUDfx1_f(void* self, int type, int value, float duration, int arg)
{
    ((cRiderMetrix*)self)->addHUDfx1(type, value, arg, duration);
}
#else
extern "C" void cRiderMetrix_addHUDfx1_f(void* self, int type, int value, float duration, int arg) __asm__("cRiderMetrix_addHUDfx1");
#endif /* HOST */
extern "C" float cRiderMetrix_evAddCash(void* self, int type, int value);

/**
 * Cashes in the current combo chain: adds its points to the run totals and shows it, then resets the chain.
 *
 * With at least 2 combo links (+0x9C, On Tour NumCombos) and positive combo points (+0xA0): Totals.TotalPoints +=
 * points, NumComboChainLinks += links, BestComboPoints and LongestCombo are raised. In a career free ride
 * (cBENewRaceInterface_newRace cGameMode kGAMEMODE_FREERIDE on cGamePath kGAMEPATH_WORLDCIRCUIT, the case
 * cRiderMetrix_earnNameAndPoints also checks) the combo pays cash instead (cRiderMetrix_evAddCash(kRMCS_ComboBonus,
 * min(points / 500, 20))); otherwise HUD effects 0x26 (points and links, 1.5 s) and kHFX_CashOrPointsAdded (0.7 s)
 * show it. Always ends with
 * cRiderMetrix_resetComboChain.
 *
 * Retail cRiderMetrix fields sit 8 bytes after On Tour's cRiderMetrixState ones up to the combo fields; the run totals
 * (On Tour tRiderStats) start at +0xFC.
 *
 * @param self_  the score object (this)
 */
// Records a trick combo (count at 0x9C, score at 0xA0) in the rider metrics and awards it.
void cRiderMetrix::earnComboChain()
{
    int n = NumCombos;
    if (n >= 2) {
        int pts = ComboPoints;
        if (pts > 0) {
            Totals.TotalPoints += pts;
            Totals.NumComboChainLinks += n;
            if (Totals.BestComboPoints < pts)
                Totals.BestComboPoints = pts;
            if (NumCombos > Totals.LongestCombo)
                Totals.LongestCombo = NumCombos;
            cBE::getBE()->getInterface(0);
            int careerFreeRide = 0;
            if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE)
                careerFreeRide = cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT;
            if (!careerFreeRide) {
                cRiderMetrix_addHUDfx1_f(((char*)this), 38, ComboPoints, 1.5f, NumCombos);
                cRiderMetrix_addHUDfx1_f(((char*)this), 0x18, ComboPoints, 0.7f, 0);
            } else {
                int cashAmount = ComboPoints / 500;
                evAddCash(kRMCS_ComboBonus, cashAmount > 20 ? 20 : cashAmount);
            }
        }
    }
    this->resetComboChain();
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_resetCurTrick);
#ifdef SKIP_ASM
/**
 * Clears the current-trick state of the score object before a new trick.
 *
 * Zeroes the trick fields +0x0 to +0x98 (stance, pending points, counts, grabs[3] at +0x60, threshold
 * indices), sets the pickup multiplier (+0x18) to 1 and the trackers (rail +0x24, press +0x2C, air +0x30,
 * hold +0x40, +0x6C, handplant +0x78) to -1 (inactive). The combo fields from +0x9C on are left alone.
 *
 */
void cRiderMetrix::resetCurTrick()
{
    CurTrickPower = 0.0f;
    CurTrickPointMult = 1.0f;
    CurTrickStylePower = 0.0f;
    InitTrickIsFakie = 0;
    InitTrickIsPipe = 0;
    InitTrickIsLateSpin = 0;
    InitTrickRailslideMode = 0;
    InitTrickPressMode = 0;
    CurTrickRailslideMode = 0;
    CurTrickRailslideDist = -1.0f;
    CurTrickPressMode = 0;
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
    CurTrickIsUber = 0;
    CurTrickUberGrind = 0;
    CurTrickUberGrindHoldSec = -1.0f;
    CurTrickNumUberGrinds = 0;
    CurTrickHandplantHoldSec = -1.0f;
    CurTrickHandplant = 0;
    CurTrickNumHandplants = 0;
    CurTrickBonusPoints = 0;
    CurTrickBigAirBonusLevel = 0;
    CurTrickLongGrabBonusLevel = 0;
    CurTrickLongPressBonusLevel = 0;
    CurTrickLongPlantBonusLevel = 0;
    CurTrickLongRailBonusLevel = 0;
    MEM_fill(&CurTrickGrabList[0], 0, 0xC);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_getCurTrickPower__FPv);
#ifdef SKIP_ASM
/**
 * Returns the current trick's power, the float at +0x14 that cRiderMetrix_getCurTrickPoints scales.
 *
 * cRiderMetrix_earnNameAndPoints divides it by 1 + the trick's repeats to get the boost earned.
 *
 * @return the trick power
 */
float cRiderMetrix::getCurTrickPower() const
{
    return CurTrickPower;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_getCurTrickStyleSubPoints);
#ifdef SKIP_ASM
/**
 * Returns the style points of the trick in progress.
 *
 * (int)(style power (+0x1C) * 10000 + 5), rounded down to a multiple of 10; no points multiplier.
 *
 * @return the style points, a multiple of 10
 */
int cRiderMetrix::getCurTrickStyleSubPoints() const
{
    int trickPoints = (int)(CurTrickStylePower * 10000.0f + 5.0f);
    return trickPoints - trickPoints % 10;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_getCurTrickPoints);
#ifdef SKIP_ASM
/**
 * Returns the points of the trick in progress, before the trick multiplier.
 *
 * (int)(mPointsMultiplier (+0x1C4) * trick power (+0x14) * 10000 + 5), rounded down to a multiple of 10.
 *
 * @return the trick points, a multiple of 10
 */
int cRiderMetrix::getCurTrickPoints() const
{
    int trickPoints = (int)(mPointsMultiplier * CurTrickPower * 10000.0f + 5.0f);
    return trickPoints - trickPoints % 10;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_getCurTrickPointsWithMult);
#ifdef SKIP_ASM
/**
 * Returns the points of the trick in progress including its pickup multiplier.
 *
 * (int)(mPointsMultiplier (+0x1C4) * point multiplier (+0x18) * trick power (+0x14) * 10000 + 5), rounded down to a
 * multiple of 10.
 *
 * @return the multiplied trick points, a multiple of 10
 */
int cRiderMetrix::getCurTrickPointsWithMult() const
{
    int trickPoints = (int)(mPointsMultiplier * CurTrickPointMult * CurTrickPower * 10000.0f + 5.0f);
    return trickPoints - trickPoints % 10;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_removeHUDfx);
#ifdef SKIP_ASM
/**
 * Removes the rider's HUD effects of one type by marking their slots free (type 0x34).
 *
 * A type below 0x22 has its own fixed slot; any other type is searched for in the slots from 0x23 up to the
 * slot count. Does nothing when the slot array (+0x1B0) is not allocated.
 *
 * @param type   the HUD effect type (On Tour eHUDFXID)
 */
void cRiderMetrix::removeHUDfx(int type)
{
    cRiderMetrix* self = this;
    if (self->HUDfx != 0)
    {
        if (type < 34)
        {
            self->HUDfx[type].ID = 52;
        }
        else
        {
            for (int i = 35; i < self->NumHUDfx; i++)
            {
                if (self->HUDfx[i].ID == type)
                {
                    self->HUDfx[i].ID = 52;
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_allocHUDfx);
#ifdef SKIP_ASM
static inline bool slotIsFreeR(const cHUDFX& s)
{
    return s.ID == 0x34;
}

/**
 * Picks the HUD message slot for a message type.
 *
 * Types below 0x22 own slot [type]. Other types take the first free slot (type 0x34) from 0x23 up; with none
 * free, the busy slot with the smallest value / maximum ratio below 1 (the least-aged one) is reused.
 *
 * @param type   the message type (On Tour eHUDFXID hfx)
 * @return the slot index, or -1 when no slot could be chosen
 */
int cRiderMetrix::allocHUDfx(int type)
{
    cRiderMetrix* self = this;
    if (type < 34)
    {
        return type;
    }
    float best = 1.0f;
    int bestIdx = -1;
    for (int i = 35; i < self->NumHUDfx; i++)
    {
        if (slotIsFreeR(self->HUDfx[i]))
        {
            return i;
        }
        float ratio = self->HUDfx[i].CurDecay / self->HUDfx[i].MaxDecay;
        if (ratio < best)
        {
            best = ratio;
            bestIdx = i;
        }
    }
    return bestIdx;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_addHUDfx);
#ifdef SKIP_ASM
// PORT: returns the slot index, but the unit's later declaration (used by
// cRiderMetrix_evAutoResetSurface) says void; bind the int-returning body here.

/**
 * Posts a text message of a type to the HUD message bank.
 *
 * Without a bank it does nothing and returns -1. Otherwise it takes a slot from cRiderMetrix_allocHUDfx() and
 * fills it with cHUDFX_set(): type, text, decay time, data, elapsed 0. A -1 from allocHUDfx is not checked.
 *
 * @param hfx  message type (On Tour eHUDFXID hfx)
 * @param displayStr  text to show, copied into the slot
 * @param decayTime  seconds the message stays
 * @param data  extra data stored in the slot (+0xC)
 * @return the slot index used, or -1 without a bank
 */
int cRiderMetrix::addHUDfx(int hfx, const char* displayStr, float decayTime, int data)
{
    if (HUDfx == 0)
        return -1;
    int idx = allocHUDfx(hfx);
    HUDfx[idx].set(hfx, (signed char*)displayStr, decayTime, data);
    return idx;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_addHUDfx1);
#ifdef SKIP_ASM
// PORT: returns the slot index, but the unit's later declarations say void;
// bind the int-returning body here.

/**
 * Posts a number message of a type to the HUD message bank, its text being the number formatted with "%d".
 *
 * Without a bank it does nothing and returns -1. Otherwise it takes a slot from cRiderMetrix_allocHUDfx() and
 * fills it with cHUDFX_set1(): type, the number (+0x14 and as text), duration, data, elapsed 0.
 *
 * @param type      message type (On Tour eHUDFXID hfx)
 * @param value     number to show (On Tour displayInt)
 * @param data       extra data stored in the slot (+0xC), such as a grade or a count
 * @param duration  seconds the message stays
 * @return the slot index used, or -1 without a bank
 */
int cRiderMetrix::addHUDfx1(int type, int value, int data, float duration)
{
    if (HUDfx == 0)
        return -1;
    int idx = allocHUDfx(type);
    HUDfx[idx].set1(type, value, duration, data);
    return idx;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_update);
#ifdef SKIP_ASM
extern "C" int cRiderMetrix_updateBonusLevelAndCalcPoints(
        cRiderMetrix* self, int* idx, float x, tHoldBonusDB* tbl, int type);
extern "C" void cRiderMetrix_updateStaticHUD(cRiderMetrix* self);






/**
 * Per-frame update of a rider's scoring: combo timer, hold and air bonuses, speed statistics and HUD effects.
 *
 * Counts the combo reset delay down and cashes the combo in (cRiderMetrix_earnComboChain) when it runs out, advances the big-air and
 * long grab/press/plant/rail bonus levels through cRiderMetrix_updateBonusLevelAndCalcPoints with their bonus tables, accumulates the speed totals
 * (max, average), updates the HUD (cRiderMetrix_updateStaticHUD) and each HUD effect slot (cHUDFX_update), and passes the trick power
 * to cSSXAudio_SetCurTrickPower.
 *
 * Retail cRiderMetrix fields sit 8 bytes after On Tour's cRiderMetrixState ones up to the combo fields; the run totals
 * (On Tour tRiderStats) start at +0xFC.
 */
void cRiderMetrix::update()
{
    float dt = Rider->mTimeScale * (1.0f / 60.0f);
    float speed = Vec4Length((*(&Rider->mVelocity)));
    if (ComboResetDelay >= 0.0f) {
        if (Rider->getMotionState() == 0 && Rider->getControlState() != CS_BoardPress) {
            ComboResetDelay = ComboResetDelay - dt;
            if (ComboResetDelay <= 0.0f) {
                earnComboChain();
            }
        }
    }
    if (CurTrickAirSec >= 0.0f) {
        CurTrickAirSec += dt;
        CurTrickBonusPoints += updateBonusLevelAndCalcPoints(CurTrickBigAirBonusLevel, CurTrickAirSec, kBigAirBonusDB,
                0x1C);
    }
    if (CurGrabHoldSec >= 0.0f) {
        CurGrabHoldSec += dt;
        CurTrickPower += CurGrabPowerPerTick;
        CurTrickBonusPoints += updateBonusLevelAndCalcPoints(CurTrickLongGrabBonusLevel, CurGrabHoldSec,
                                                             kLongGrabBonusDB, 0x20);
    }
    if (CurTrickRailslideDist >= 0.0f) {
        float stepDist = speed * dt;
        CurTrickRailslideDist += stepDist;
        CurTrickPower += stepDist * 5e-05f;
        t4Vector up = (*(&Rider->mMatrix.row[2]));
        if (up.z < 0.0f) {
            CurTrickStylePower += stepDist * 0.0002f;
        }
        CurTrickBonusPoints += updateBonusLevelAndCalcPoints(CurTrickLongRailBonusLevel, CurTrickRailslideDist,
                                                             kLongRailBonusDB, 29);
    }
    if (CurTrickPressSec >= 0.0f) {
        CurTrickPressSec += dt;
        CurTrickPower += dt * 0.01f;
        CurTrickBonusPoints += updateBonusLevelAndCalcPoints(CurTrickLongPressBonusLevel, CurTrickPressSec,
                                                             kLongPressBonusDB, 0x1E);
    }
    if (CurTrickUberGrindHoldSec >= 0.0f) {
        CurTrickUberGrindHoldSec += dt;
        CurTrickPower += dt * 0.049999997f;
    }
    if (CurTrickHandplantHoldSec >= 0.0f) {
        CurTrickHandplantHoldSec += dt;
        CurTrickPower += dt * 0.049999997f;
        CurTrickBonusPoints += updateBonusLevelAndCalcPoints(CurTrickLongPlantBonusLevel, CurTrickHandplantHoldSec,
                                                             kLongPlantBonusDB, 0x1F);
    }
    CurAvgSpeedCPS = CurAvgSpeedCPS * 0.9f + speed * 0.1f;
    Totals.SumSpeedCPS += speed;
    Totals.SumTick += 1.0f;
    if (Totals.MaxAvgSpeedCPS < CurAvgSpeedCPS) {
        Totals.MaxAvgSpeedCPS = CurAvgSpeedCPS;
    }
    if (Totals.MaxSpeedCPS < speed) {
        Totals.MaxSpeedCPS = speed;
    }
    updateStaticHUD();
    if ((HUDfx) != 0) {
        for (int i = 0; i < NumHUDfx; i++) {
            HUDfx[i].update();
        }
    }
    memset(((char*)&ActiveFXListCache[0]), 0, 8);
    IsActiveFXListCacheInvalid = 1;
    cAudioInterface_bxAudio()->SetCurTrickPower((Rider), CurTrickPower);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_updateStaticHUD);
#ifdef SKIP_ASM
extern "C" int cRiderMetrix_calcTrickLevel(cRiderMetrix* self, int points);
extern char str_STALLED[];
extern char str_OFF_AXIS[];
extern char str_INVERTED[];
extern char str_LATE_SPIN[];
extern char str_LATE_FLIP[];





static inline bool slotFree_117FE0(const cHUDFX* s)
{
    return s->ID == 0x34;
}

static inline float approach_117FE0(float target, float cur, float step)
{
    float r;
    if (target + step < cur)
        r = cur - step;
    else if (cur < target - step)
        r = cur + step;
    else
        r = target;
    return r;
}

static inline bool subStateIs_117FE0(cRiderHandler* s, int st)
{
    return s->RiderState == st;
}


/**
 * Refreshes the rider's on-screen trick HUD: current trick points, recovery meter and the spin/flip direction
 * indicators.
 *
 * Skipped for a rider with no HUD bank. Shows the current trick points (cRiderMetrix_getCurTrickPoints) at their level (cRiderMetrix_calcTrickLevel)
 * and plays the points sound; in control state 8 shows the wipeout-recovery meter (effect 11). In the prewind (2) or
 * spin (5) control states it places the input dial (effect 13, eased toward the stick angle) and lights one of eight
 * direction effects (0x10-0x17) from the flip/spin angle with its neighbours weighted by cSpinControl_getInvertScale /
 * getOffAxisScale, then labels the trick STALLED, OFF_AXIS and so on from the difference between input and actual
 * angle; other states clear those effects.
 *
 */
void cRiderMetrix::updateStaticHUD()
{
    cRiderMetrix* self = this;
    if (self->HUDfx == 0)
        return;
    int pts = self->getCurTrickPoints();
    if (pts > 0) {
        self->addHUDfx1(1, pts, self->calcTrickLevel(pts), -1.0f);
        cAudioInterface_bxAudio()->PointsEvent(self->Rider, pts);
    }
    if (self->Rider->getControlState() == CS_Wipeout && !subStateIs_117FE0(((self->Rider)->mRiderHandler), 3))
        self->HUDfx[11].setAsync(11, 0, MinOf(((self->Rider)->mRiderHandler)->RecoverPercent, 1.0f), 0);
    else
        self->removeHUDfx(11);
    self->removeHUDfx(0x10);
    self->removeHUDfx(17);
    self->removeHUDfx(18);
    self->removeHUDfx(19);
    self->removeHUDfx(20);
    self->removeHUDfx(21);
    self->removeHUDfx(22);
    self->removeHUDfx(23);
    if (self->Rider->getControlState() != CS_Prewind && self->Rider->getControlState() != CS_Spin) {
        self->removeHUDfx(0xC);
        self->removeHUDfx(13);
        self->removeHUDfx(0xF);
        self->removeHUDfx(0xE);
    } else {
        int fail = 0;
        float angle;
        if (self->Rider->getControlState() == CS_Prewind)
            angle = self->Rider->mRiderHandler->cPrewindControl::getFlipSpinInputAng(&fail);
        else
            angle = self->Rider->mRiderHandler->cSpinControl::getFlipSpinInputAng(&fail);
        if (fail != 0) {
            self->removeHUDfx(13);
        } else {
            float dialPct = angle * (1.0f / 6.2831855f) + fCos((float)AITick() * deg2rad(6.0f)) * 0.03f;
            if (dialPct < 0.0f)
                dialPct += 1.0f;
            if (!slotFree_117FE0(&self->HUDfx[13])) {
                float cur = self->HUDfx[13].CurDecay / self->HUDfx[13].MaxDecay;
                float dialDelta = cur - dialPct;
                if (dialDelta > 0.5f) {
                    dialPct = approach_117FE0(dialPct, cur - 1.0f, 1.0f / 30.0f);
                    if (dialPct < 0.0f)
                        dialPct += 1.0f;
                } else if (dialDelta < -0.5f) {
                    dialPct = approach_117FE0(dialPct, cur + 1.0f, 1.0f / 30.0f);
                    if (dialPct > 1.0f)
                        dialPct -= 1.0f;
                } else {
                    dialPct = approach_117FE0(dialPct, cur, 1.0f / 30.0f);
                }
            }
            self->HUDfx[13].setAsync(13, 0, dialPct, 0);
        }
        if (self->Rider->getControlState() == CS_Prewind) {
            if (fail != 0)
                self->removeHUDfx(0xC);
            else
                self->addHUDfx1(0xC, 0, 0, -1.0f);
        } else {
            int fail2 = 0;
            float yaw = self->Rider->mRiderHandler->getFlipSpinAng(&fail2);
            if (fail2 != 0) {
                self->removeHUDfx(0xC);
                self->removeHUDfx(13);
                self->removeHUDfx(0xF);
                self->removeHUDfx(0xE);
            } else {
                self->addHUDfx1(0xC, 0, 0, -1.0f);
                int invertZone1 = kHFX_Null;
                int invertZone2 = kHFX_Null;
                int offAxisZone1 = kHFX_Null;
                int offAxisZone2 = kHFX_Null;
                int main;
                                if (AbsF(yaw) > deg2rad(157.5f)) {
                    main = 0x10;
                } else if (yaw > deg2rad(112.5f)) {
                    main = 23;
                    invertZone1 = 21;
                    invertZone2 = 22;
                    offAxisZone1 = 17;
                    offAxisZone2 = 0x10;
                } else if (yaw > deg2rad(67.5f)) {
                    main = 22;
                } else if (yaw > deg2rad(22.5f)) {
                    main = 21;
                    invertZone1 = 23;
                    invertZone2 = 22;
                    offAxisZone1 = 19;
                    offAxisZone2 = 20;
                } else if (yaw < -deg2rad(112.5f)) {
                    main = 17;
                    invertZone1 = 19;
                    invertZone2 = 18;
                    offAxisZone1 = 23;
                    offAxisZone2 = 0x10;
                } else if (yaw < -deg2rad(67.5f)) {
                    main = 18;
                } else if (yaw < -deg2rad(22.5f)) {
                    main = 19;
                    invertZone1 = 17;
                    invertZone2 = 18;
                    offAxisZone1 = 21;
                    offAxisZone2 = 20;
                } else {
                    main = 20;
                }
                float w1 = self->Rider->mRiderHandler->getInvertScale();
                float w2 = self->Rider->mRiderHandler->getOffAxisScale();
                self->HUDfx[main].setAsync(main, 0, 1.0f, 0);
                if (invertZone1 != kHFX_Null)
                    self->HUDfx[invertZone1].setAsync(invertZone1, 0, w1, 1);
                if (invertZone2 != kHFX_Null)
                    self->HUDfx[invertZone2].setAsync(invertZone2, 0, w1, 1);
                if (offAxisZone1 != kHFX_Null)
                    self->HUDfx[offAxisZone1].setAsync(offAxisZone1, 0, w2, 2);
                if (offAxisZone2 != kHFX_Null)
                    self->HUDfx[offAxisZone2].setAsync(offAxisZone2, 0, w2, 2);
                int prev = 0;
                if (!slotFree_117FE0(&self->HUDfx[14]))
                    prev = self->HUDfx[14].Data;
                int kind = 0;
                if (fail == 0) {
                    float diff = yaw - angle;
                    float wrapTurns = diff * (1.0f / 6.2831855f) + 0.5f;
                    float fl = TruncF(wrapTurns);
                    if (wrapTurns < fl)
                        fl -= 1.0f;
                    diff -= fl * 6.2831855f;
                    float styleMult = 0.0f;
                    float ad = AbsF(diff);
                    if (ad > deg2rad(157.5f)) {
                        self->addHUDfx(0xE, str_STALLED, -1.0f, 1);
                        kind = 1;
                        if (AbsF(yaw) > deg2rad(157.5f) || AbsF(yaw) < deg2rad(22.5f)) {
                            styleMult = 1.0f;
                        } else {
                            styleMult = 2.0f;
                            if (AbsF(yaw) > deg2rad(67.5f) && AbsF(yaw) < deg2rad(112.5f))
                                styleMult = 5.0f;
                        }
                    } else if (ad > deg2rad(67.5f)) {
                        float delSign = diff * yaw;
                        if ((delSign > 0.0f && AbsF(yaw) > deg2rad(90.0f)) ||
                            (delSign < 0.0f && AbsF(yaw) < deg2rad(90.0f))) {
                            if (w2 > 0.1f) {
                                self->addHUDfx(0xE, str_OFF_AXIS, -1.0f, 2);
                                styleMult = 3.0f;
                                kind = 2;
                            }
                        } else if (w1 > 0.1f) {
                            self->addHUDfx(0xE, str_INVERTED, -1.0f, 3);
                            styleMult = 2.0f;
                            kind = 3;
                        }
                    } else if (ad > deg2rad(22.5f)) {
                        float aa = AbsF(angle);
                        if (aa < deg2rad(45.0f) || aa > deg2rad(135.0f)) {
                            self->addHUDfx(0xE, str_LATE_SPIN, -1.0f, 4);
                            styleMult = 1.0f;
                            kind = 4;
                        } else {
                            styleMult = 2.0f;
                            self->addHUDfx(0xE, str_LATE_FLIP, -1.0f, 5);
                            kind = 5;
                        }
                    }
                    if (styleMult == 0.0f) {
                        self->removeHUDfx(0xF);
                        self->removeHUDfx(0xE);
                    } else {
                        self->addHUDfx1(0xF, (int)styleMult, 0, -1.0f);
                        self->CurTrickStylePower += styleMult * (1.0f / 1200.0f);
                        if (kind != prev) {
                            int x = self->getCurTrickStyleSubPoints();
                            int dispPoints = self->CurTrickBonusPoints + x;
                            self->HUDfx[2].setAsync(2, dispPoints, 0.0f, x);
                        }
                    }
                }
            }
        }
    }
    float potentialPct;
    if (slotFree_117FE0(&self->HUDfx[5])) {
        potentialPct = self->Rider->BoostPowerBar;
    } else {
        float actualLevel = self->Rider->BoostPowerBar;
        float target;
        if (self->Rider->mBoostMode != kBOOST_Off)
            target = actualLevel + self->CurTrickPower;
        else
            target = actualLevel;
        potentialPct = approach_117FE0(MinOf(target, 1.0f), self->HUDfx[5].CurDecay / self->HUDfx[5].MaxDecay,
                                       1.0f / 60.0f);
    }
    float actualPct;
    if (slotFree_117FE0(&self->HUDfx[6]))
        actualPct = self->Rider->BoostPowerBar;
    else
        actualPct = approach_117FE0(
                self->Rider->BoostPowerBar, self->HUDfx[6].CurDecay / self->HUDfx[6].MaxDecay, 1.0f / 60.0f);
    self->HUDfx[5].setAsync(5, 0, potentialPct, 0);
    self->HUDfx[6].setAsync(6, 0, actualPct, 0);
    if (self->Rider->mUberLevel == 0) {
        self->removeHUDfx(8);
    } else {
        if (slotFree_117FE0(&self->HUDfx[8]))
            self->HUDfx[8].setAsync(8, 0, 0.0f, 0);
        int n = self->Rider->mUberLevel;
        if (n >= 11)
            n = 10;
        int lvl = n - 1;
        float cur = self->HUDfx[8].CurDecay / self->HUDfx[8].MaxDecay;
        float curPct = approach_117FE0(MinOf((float)lvl * (1.0f / 9.0f), 1.0f), cur, 0.0066666673f);
        self->HUDfx[8].setAsync(8, 0, curPct, lvl);
    }
    int uberCount = self->Rider->mUberLevel;
    if (uberCount >= 11)
        uberCount = 10;
    int left = 10 - uberCount;
    if ((self->CurTrickIsUber != 0 || self->CurTrickNumUbers != 0) && left > 0) {
        int k = self->CurTrickNumUbers;
        if (self->CurTrickIsUber != 0)
            k++;
        if (left < k)
            k = left;
        if (slotFree_117FE0(&self->HUDfx[10])) {
            self->HUDfx[10].setAsync(10, 0, 0.0f, 0);
            cAudioInterface_bxAudio()->StartUberSpin(self->Rider);
        }
        float cur = self->HUDfx[10].CurDecay / self->HUDfx[10].MaxDecay;
        float curPct = approach_117FE0(MinOf((float)k * (1.0f / 9.0f), 1.0f), cur, 1.0f / 60.0f);
        self->HUDfx[10].setAsync(10, 0, curPct, k);
    } else {
        if (!slotFree_117FE0(&self->HUDfx[10]))
            cAudioInterface_bxAudio()->EndUberSpin(self->Rider);
        self->removeHUDfx(10);
    }
    if (slotFree_117FE0(&self->HUDfx[9])) {
        if (self->Rider->mUberTimer > 0.0f) {
            self->HUDfx[9].setAsync(9, 0, 0.0f, 0);
            cAudioInterface_bxAudio()->MaxPowerEvent(self->Rider);
        }
    } else {
        float cur = self->HUDfx[9].CurDecay / self->HUDfx[9].MaxDecay;
        if (cur == 1.0f && self->Rider->mUberTimer == 0.0f) {
            self->removeHUDfx(9);
            cAudioInterface_bxAudio()->LoseMaxPowerEvent(self->Rider);
        } else {
            self->HUDfx[9].setAsync(9, 0, approach_117FE0(1.0f - self->Rider->mUberTimer * 0.05f, cur,
                                            1.0f / 60.0f), self->Rider->mUberLevel > 11 ? 11 : self->Rider->mUberLevel);
        }
    }
    self->HUDfx[7].setAsync(7, self->Totals.TotalPoints, 0.0f, 0);
    cHUDFX* comboSlot = &self->HUDfx[3];
    if (!slotFree_117FE0(comboSlot)) {
        int want = self->ComboPoints;
        int have = self->HUDfx[3].DisplayInt;
        float cur = self->HUDfx[3].CurDecay / self->HUDfx[3].MaxDecay;
        int dispPoints;
        if (want + 70 < have)
            dispPoints = have - 70;
        else if (have < want - 70)
            dispPoints = have + 70;
        else
            dispPoints = want;
        comboSlot->setAsync(3, dispPoints, approach_117FE0(1.0f, cur, 1.0f / 60.0f), self->NumCombos);
        if (self->ComboResetDelay < 0.0f)
            self->HUDfx[3].AdditionalData = 4;
        else
            self->HUDfx[3].AdditionalData = (int)(self->ComboResetDelay * 3.266667f);
    }
    int x = self->getCurTrickStyleSubPoints();
    cHUDFX* invertZone2 = &self->HUDfx[2];
    int val = self->CurTrickBonusPoints + x;
    if (!slotFree_117FE0(invertZone2)) {
        float curPct;
        if (self->HUDfx[2].DisplayInt - self->HUDfx[2].Data == self->CurTrickBonusPoints)
            curPct = approach_117FE0(1.0f, self->HUDfx[2].CurDecay / self->HUDfx[2].MaxDecay, 1.0f / 60.0f);
        else
            curPct = 0.0f;
        invertZone2->setAsync(2, val, curPct, x);
    } else if (val > 0) {
        invertZone2->setAsync(2, val, 0.0f, x);
    }
    cBEEconInterface* stats = (cBEEconInterface*)cBE::getBE()->getInterface(11);
    int moneyTotal = stats->getMoney1(self->Rider->getAIIndex());
    self->HUDfx[25].setAsync(25, moneyTotal, 0.0f, 0);
    if (!slotFree_117FE0(&self->HUDfx[4])) {
        int have = self->HUDfx[4].DisplayInt;
        float cur = self->HUDfx[4].CurDecay / self->HUDfx[4].MaxDecay;
        self->HUDfx[4].setAsync(4, have, approach_117FE0(1.0f, cur, 1.0f / 60.0f), 0);
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_addTrick);
#ifdef SKIP_ASM
/**
 * Announces a landed trick: shows its generated name on the HUD and tells the world scripts.
 *
 * gGenTrickName into a 256-byte buffer, cRiderMetrix_addHUDfx(0, name, 3.0f, @p repeat), then
 * cWScriptMan::eventTrick on cWScriptMan::TheWScriptMan.
 *
 * @param id  the trick (On Tour tTrickNameDef *td)
 * @param repeat  On Tour isRepeat: the trick repeats a recent one
 */
void cRiderMetrix::addTrick(const tTrickNameDef* id, bool repeat)
{
    char buf[0x100];
    gGenTrickName(buf, (const sTrickDesc*)id, 0xFF);
    addHUDfx(0, buf, 3.0f, repeat);
    cWScriptMan::TheWScriptMan->eventTrick(id);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_addGrab);
#ifdef SKIP_ASM
/**
 * Adds a grab to the current trick's three-entry grab list (+0x60).
 *
 * The grab goes into the first empty entry; when it equals the last entry already filled, it is not added again.
 *
 * @param value  the grab id
 */
void cRiderMetrix::addGrab(int value)
{
    cRiderMetrix* self = this;
    for (int i = 0; i < 3; i++)
    {
        if (self->CurTrickGrabList[i] == 0)
        {
            self->CurTrickGrabList[i] = value;
            break;
        }
        if (self->CurTrickGrabList[i] == value && i < 2 && self->CurTrickGrabList[i + 1] == 0)
        {
            self->CurTrickGrabList[i] = value;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_addToHistory);
#ifdef SKIP_ASM
static inline int func_trickIdEqual(const void* a, const void* b, int size)
{
    const unsigned char* p = (const unsigned char*)a;
    const unsigned char* q = (const unsigned char*)b;
    while (size--) {
        if (*p != *q) {
            return 0;
        }
        p++;
        q++;
    }
    return 1;
}

/**
 * Records a trick in the ten-entry history (+0xA8, index +0xF8) and returns how many times it was already there.
 *
 * Returns 0 without recording when any of the words at +0x8, +0x20, +0x28, +0x70 or +0x7C is set. The 8-byte trick id
 * is compared with all ten entries only when its flag fields are not the two excluded values ((w1 & 0x3F800) == 0x800
 * or (w0 & 0xFC00000) == 0x400000); it is then stored at the ring index.
 *
 * @param self_  the cRiderMetrix (this)
 * @param id_  the trick name id (8 bytes)
 * @return the number of earlier copies
 */
// Don't copy id_ into a local: a separate local shifts every register by one.
int cRiderMetrix::addToHistory(const tTrickNameDef* id_)
{
    cRiderMetrix* self = this;
    int count;

    if (self->InitTrickIsLateSpin != 0 || self->CurTrickRailslideMode != 0 || self->CurTrickUberGrind != 0 || self->CurTrickHandplant != 0 || self->CurTrickPressMode != 0) {
        return 0;
    }
    count = 0;
    if (id_->lateGrab != 1 && id_->special != 1) {
        for (int i = 0; i < 10; i++) {
            if (func_trickIdEqual(id_, &self->TrickHistory[i], 8)) {
                count++;
            }
        }
    }
    self->TrickHistory[self->TrickHistoryPtr] = *id_;
    self->TrickHistoryPtr++;
    self->TrickHistoryPtr %= 10;
    return count;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_updateBonusLevelAndCalcPoints);
#ifdef SKIP_ASM
/**
 * Steps a hold/air bonus up a level when its measure passes the next threshold, and returns the bonus points earned.
 *
 * Looks at entry *@p idx of @p tbl ({threshold, points}); a negative threshold ends the table. When @p x reaches it:
 * points = (int)(entry points * mPointsMultiplier + 0.5), the level advances, HUD effects 0x1C-0x20 are
 * removed and effect @p type shows the points and threshold for 1.5 s.
 *
 * @param idx  the bonus level to test and advance (On Tour curBonusLevel)
 * @param tbl  the bonus table (On Tour tHoldBonusDB): {threshold, points} pairs ending with a negative threshold
 * @param type  the HUD effect to show on advancing (On Tour hfxAdvance)
 * @param x  the current measure, e.g. air or hold seconds (On Tour curMeasure)
 * @return the bonus points earned, or 0
 */
int cRiderMetrix::updateBonusLevelAndCalcPoints(int& idx, float x, const tHoldBonusDB* tbl, int type)
{
    float stepThreshold = tbl[idx].minTarget;
    if (stepThreshold < 0.0f) return 0;
    if (stepThreshold <= x)
    {
        float pointsMult = mPointsMultiplier;
        int pointsEarned = (int)(tbl[idx].points * pointsMult + 0.5f);
        idx = idx + 1;
        removeHUDfx(0x1C);
        removeHUDfx(29);
        removeHUDfx(0x1E);
        removeHUDfx(0x1F);
        removeHUDfx(0x20);
        addHUDfx1(type, pointsEarned, (int)stepThreshold, 1.5f);
        return pointsEarned;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_calcTrickLevel);
#ifdef SKIP_ASM
/**
 * Rates a trick's points on a 0-5 level scale.
 *
 * Thresholds: < 1000 -> 0, < 2500 -> 1, < 4000 -> 2, < 7500 -> 3, < 11500 -> 4, else 5.
 *
 * @param points  the trick's points (On Tour trickPoints)
 * @return the level, 0 to 5
 */
int cRiderMetrix::calcTrickLevel(int points) const
{
    if (points < 1000)
    {
        return 0;
    }
    if (points < 2500)
    {
        return 1;
    }
    if (points < 4000)
    {
        return 2;
    }
    if (points < 7500)
    {
        return 3;
    }
    if (points < 11500)
    {
        return 4;
    }
    return 5;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evReset);
#ifdef SKIP_ASM
extern "C" int cRiderMetrix_losePoints(cRiderMetrix* self);

/**
 * Scores a reset: the trick in progress is lost, the combo ends and a boost penalty is returned.
 *
 * Adds cRiderMetrix_losePoints to Totals.TotalPointsLostToResets (+0x1A4), resets the current trick and combo chain
 * and increments Totals.NumResets (+0x120).
 *
 * @param isUserReset  On Tour isUserReset: the player asked for the reset
 * @return the boost change: -0.7 x the rider's unk_2F8 for a user reset, else -0.1 x it
 */
float cRiderMetrix::evReset(bool isUserReset)
{
    Totals.TotalPointsLostToResets += this->losePoints();
    this->resetCurTrick();
    this->resetComboChain();
    Totals.NumResets += 1;
    if (!isUserReset)
        return Rider->BoostPowerBar * -0.1f;
    return Rider->BoostPowerBar * -0.7f;
}
#endif

//99.38% - identical instructions; jal addend differs only because the
// callee sits at a different .text offset in our object than in the target
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evFinishRace);
#ifdef SKIP_ASM
/**
 * Scores crossing the finish line: banks the current combo.
 *
 * @return 0.0 (no boost change)
 */
float cRiderMetrix::evFinishRace()
{
    earnComboChain();
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evFrag);
#ifdef SKIP_ASM
/**
 * Scores knocking another rider down: counts the frag, shows it and earns a boost.
 *
 * Totals.NumFrags (+0x128) += 1 and HUD effect 0x2C for 1.5 s.
 *
 * @return 1.0, the boost the frag earns
 */
float cRiderMetrix::evFrag()
{
    Totals.NumFrags += 1;
    addHUDfx1(44, 0, 0, 1.5f);
    return 1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evCollectMultiplier);
#ifdef SKIP_ASM
/**
 * Records a collected multiplier and shows it when it beats the best so far.
 *
 * Increments the multiplier count (Totals.NumMultipliers); with a HUD bank (HUDfx) and @p value above the stored best
 * (CurTrickPointMult) it shows HUD effect 4 with (int) @p value (cHUDFX_setAsync on HUDfx[4]) and stores the new best.
 *
 * @param value  the multiplier
 * @return 0.0 (no boost)
 */
float cRiderMetrix::evCollectMultiplier(float value)
{
    Totals.NumMultipliers += 1;
    cHUDFX* hudBank = HUDfx;
    if (hudBank != 0)
    {
        if (CurTrickPointMult < value)
        {
            hudBank[4].setAsync(4, (int)value, 0.0f, 0);
            CurTrickPointMult = value;
        }
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evCheckpoint);
#ifdef SKIP_ASM
static inline bool rmRiderFlags_1194C0(char* vvr)
{
    cRider* vr = (cRider*)vvr;
    cRider* r = (cRider*)vr;
    return r->mIsHuman != 0 && r->mIsLocal != 0;
}

/**
 * Scores passing a checkpoint: a human rider gets the checkpoint's time bonus shown.
 *
 * Only for a human rider (cBeing vtable slot 8): cGameModeMan_riderCheckpointHit (On Tour cGameModeMan::riderCheckpointHit) with the
 * rider's id (slot 7) and @p timeBonusSec; when accepted, HUD effect 0x29 shows @p timeBonusSec for 2.5 s and, when the rider's +0x874 and
 * +0x87C are both set, cSSXAudio_SpeakArcadeCheckpoint plays the checkpoint sound.
 *
 * @param timeBonusSec  the checkpoint's time bonus in seconds (On Tour sec)
 * @return 0.0 (no boost change)
 */
float cRiderMetrix::evCheckpoint(int timeBonusSec)
{
    if (Rider->isHuman() != 0)
    {
        cGameModeMan* mgr = SSXApp->GameModeMan;
        if (mgr->riderCheckpointHit(Rider->getAIIndex(), timeBonusSec) != 0)
        {
            addHUDfx1(41, timeBonusSec, 0, 2.5f);
            if (rmRiderFlags_1194C0((char*)Rider))
            {
                cAudioInterface_bxAudio()->SpeakArcadeCheckpoint(Rider, 1);
            }
        }
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evSplitTime);
#ifdef SKIP_ASM
/**
 * Shows HUD effect 42 with @p value for 5 seconds.
 *
 * Called by cGMTimeHandler_riderCheckpointHit (game mode) with a time difference in seconds.
 *
 * @param value  the value to show
 * @return 0.0
 */
float cRiderMetrix::evSplitTime(int value)
{
    addHUDfx1(42, value, 0, 5.0f);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evSplitPoints);
#ifdef SKIP_ASM
/**
 * Shows HUD effect 43 with @p value for 5 seconds.
 *
 * Called by cGMPointHandler_riderCheckpointHit (game mode) with a points difference.
 *
 * @param value  the value to show
 * @return 0.0
 */
float cRiderMetrix::evSplitPoints(int value)
{
    addHUDfx1(43, value, 0, 5.0f);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evAddPoints);
#ifdef SKIP_ASM
// View of sGameSettings (defined later in this unit); bound to the same symbol by asm label. Through the real cBERaceDB
// (be/beintnewrace.h) g++ merges the two byte tests below into one halfword compare, so these two functions keep the
// byte-aligned views.
struct sGameSettings_119608 {
    char pad_0x00[0x48];
    signed char eventKind; // 0x48: cBERaceDB::cGameMode
    signed char gameType;  // 0x49: cBERaceDB::cGamePath
};
extern sGameSettings_119608 cBENewRaceInterface_newRace_119608 __asm__("cBENewRaceInterface_newRace");

/**
 * Adds trick points to the score (+0x198), or turns them into cash in a career free ride.
 *
 * The points are scaled by the multiplier at +0x1C4 and rounded. In a career free ride (cBENewRaceInterface_newRace
 * cGameMode kGAMEMODE_FREERIDE on cGamePath kGAMEPATH_WORLDCIRCUIT) they become cash:
 * cRiderMetrix_evAddCash(kRMCS_BonusCash, points / 500, at most 20); otherwise HUD effects 35 (2.5 s) and 0x18 (0.7 s)
 * show them. The score grows either way. The new-race interface is fetched and not used.
 *
 * @param pts  the points
 * @return 0.0
 */
float cRiderMetrix::evAddPoints(int pts)
{
    int points = (int)(pts * mPointsMultiplier + 0.5f);
    cBE::getBE()->getInterface(0);
    int career = cBENewRaceInterface_newRace_119608.eventKind == kGAMEMODE_FREERIDE
                 && cBENewRaceInterface_newRace_119608.gameType == kGAMEPATH_WORLDCIRCUIT;
    if (!career)
    {
        addHUDfx1(35, points, 0, 2.5f);
        addHUDfx1(0x18, points, 0, 0.7f);
    }
    else
    {
        int amount = points / 500;
        if (amount > 20)
        {
            amount = 20;
        }
        evAddCash(kRMCS_BonusCash, amount);
    }
    Totals.TotalPoints += points;
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evGrabHold);
#ifdef SKIP_ASM
/**
 * Scores the start of a grab: its base points, its hold rate and the uber flag.
 *
 * From the BAGT interface (BE interface 6): trick power (+0x14, CurTrickPower) += getGrabPoints(@p id) / 10000 and the
 * grab power per tick (+0x3C) = getGrabPointsPerSec(@p id) / 600000. The hold timer (+0x40) starts at 0 if idle, grab
 * ids >= 0x23 (ubers) set CurTrickIsUber (+0x5C), and the combo timer is suspended (cRiderMetrix_cancelComboChainReset). Field names are On
 * Tour's cRiderMetrixState ones, which sit 8 bytes lower there.
 *
 * @param id  the grab (On Tour eTrickNameGrab grabID); ids from 0x23 are uber tricks
 * @return 0.0 (no boost change)
 */
float cRiderMetrix::evGrabHold(int id)
{
    float zero = 0.0f;
    cBEBAGTInterface* iface = (cBEBAGTInterface*)cBE::getBE()->getInterface(6);
    float perGrabPower = iface->getGrabPoints(id) * 0.0001f;
    float perGrabTickPower = iface->getGrabPointsPerSec(id) * 1.6666667e-6f;
    CurTrickPower += perGrabPower;
    CurGrabPowerPerTick = perGrabTickPower;
    if (CurGrabHoldSec < zero)
    {
        CurGrabHoldSec = zero;
    }
    if (id >= 35)
    {
        CurTrickIsUber = 1;
    }
    cancelComboChainReset();
    return zero;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evReleaseGrab);
#ifdef SKIP_ASM
/**
 * Scores the end of a grab: records it in the trick and banks its hold time.
 *
 * cRiderMetrix_addGrab (On Tour addGrab) adds @p grabID to the grab list. Ids >= 0x23 count as ubers (+0x54), and as super ubers
 * (+0x58) while the rider's mUberLevel >= 6; ids >= 0x13 as tweaks (+0x50); others as grabs (+0x4C). The hold time
 * (+0x40) raises the longest hold (+0x48) and adds to the total (+0x44); the uber flag clears and the timer goes back
 * to -1. Field names are On Tour's cRiderMetrixState ones, which sit 8 bytes lower there.
 *
 * @param riderMetrix  the score object (this)
 * @param grabID  the grab released (On Tour eTrickNameGrab grabID)
 * @return 0.0 (no boost change)
 */
float cRiderMetrix::evReleaseGrab(int grabID)
{
    addGrab(grabID);
    if (grabID >= 35)
    {
        (CurTrickNumUbers)++;
        if (Rider->mUberLevel >= 6)
            (CurTrickNumSuperUbers)++;
    }
    else if (grabID >= 19)
    {
        (CurTrickNumTweaks)++;
    }
    else
    {
        (CurTrickNumGrabs)++;
    }
    float holdTime = CurGrabHoldSec;
    CurTrickMaxGrabHoldSec = MaxOf(holdTime, CurTrickMaxGrabHoldSec);
    CurTrickIsUber = 0;
    CurGrabHoldSec = -1.0f;
    CurTrickTotalGrabHoldSec += holdTime;
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evSpin);
#ifdef SKIP_ASM
/**
 * Scores the trick's spin: the spin angle so far is worth 0.1 trick power per full turn.
 *
 * Trick power (+0x14) loses |old spin angle (+0x34)| / (20 pi) and gains |@p x| / (20 pi), floored at 0; the spin angle
 * becomes @p x. The C definition is cRiderMetrix_evSpin (the unit also declares cRiderMetrix_evSpin with another prototype).
 * Field names are On Tour's cRiderMetrixState ones, which sit 8 bytes lower there.
 *
 * @param x  the trick's total spin so far, in radians (On Tour rad)
 * @return 0.0 (no boost change)
 */
float cRiderMetrix::evSpin(float x)
{
    CurTrickPower -= AbsF(CurTrickSpinAng) * 0.015915493f;
    CurTrickSpinAng = x;
    CurTrickPower += AbsF(x) * 0.015915493f;
    CurTrickPower = MaxOf(CurTrickPower, 0.0f);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evFlip);
#ifdef SKIP_ASM
/**
 * Scores the trick's flip: the flip angle so far is worth 0.18 trick power per full flip.
 *
 * Trick power (+0x14) loses |old flip angle (+0x38)| * 0.18 / (2 pi) and gains |@p x| * 0.18 / (2 pi), floored at 0;
 * the flip angle becomes @p x.
 *
 * @param x  the trick's total flip so far, in radians (On Tour rad)
 * @return 0.0 (no boost change)
 */
float cRiderMetrix::evFlip(float x)
{
    CurTrickPower -= AbsF(CurTrickFlipAng) * 0.028647885f;
    CurTrickFlipAng = x;
    CurTrickPower += AbsF(x) * 0.028647885f;
    CurTrickPower = MaxOf(CurTrickPower, 0.0f);
    return 0.0f;
}
#endif

//99.29%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evRailSpin__FPvi);
#ifdef SKIP_ASM
/**
 * Scores a spin onto or off a rail: records the rail-slide mode, then scores the spin angle.
 *
 * Stores @p rsm as the current rail-slide mode (+0x20) and tail-calls evSpin with @p rad.
 *
 * @param rsm  the rail-slide mode (On Tour rsm)
 * @param rad  the trick's total spin so far, in radians (On Tour rad)
 * @return evSpin's result (0.0)
 */
float cRiderMetrix::evRailSpin(float rad, int rsm)
{
    CurTrickRailslideMode = rsm;
    return evSpin(rad);
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evUberGrindStart__FPvii);
#ifdef SKIP_ASM
/**
 * Scores the start of an uber grind: records which grind and the rail mode, and marks the trick as uber.
 *
 * Zeroes the grind hold time (+0x6C), stores @p rsm as the initial and current rail-slide mode (+0xC, +0x20), @p grindID as
 * the uber grind (+0x70) and sets CurTrickIsUber (+0x5C).
 *
 * @param grindID  the uber grind (On Tour eTrickNameUberGrind grindID)
 * @param rsm  the rail-slide mode (On Tour rsm)
 * @return 0.0, read back from the hold time just zeroed
 */
float cRiderMetrix::evUberGrindStart(int grindID, int rsm)
{
    CurTrickUberGrindHoldSec = 0.0f;
    InitTrickRailslideMode = rsm;
    CurTrickRailslideMode = rsm;
    CurTrickUberGrind = grindID;
    CurTrickIsUber = 1;
    return CurTrickUberGrindHoldSec;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evUberGrindEnd);
#ifdef SKIP_ASM
extern "C" float cRiderMetrix_earnNameAndPoints(
        cRiderMetrix* self, bool stance, int alternate, int style, int flag, bool takeoff);

/**
 * Scores the end of an uber grind: earns the trick and starts a new one on the same rail.
 *
 * Increments the uber (+0x54) and uber-grind (+0x74) counts, calls cRiderMetrix_earnNameAndPoints with no flags,
 * resets the current trick and restores the rail distance (+0x24) and air time (+0x30) with @p rsm as the initial and
 * current rail-slide mode.
 *
 * @param rsm  the rail-slide mode to continue with (On Tour rsm)
 * @return the boost earnNameAndPoints returns
 */
float cRiderMetrix::evUberGrindEnd(int rsm)
{
    float curDist = CurTrickRailslideDist;
    float curAir = CurTrickAirSec;
    (CurTrickNumUbers)++;
    (CurTrickNumUberGrinds)++;
    float powerUp = earnNameAndPoints(false, 0, 0, 0, false);
    this->resetCurTrick();
    InitTrickRailslideMode = rsm;
    CurTrickRailslideMode = rsm;
    CurTrickRailslideDist = curDist;
    CurTrickAirSec = curAir;
    return powerUp;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evPressStart);
#ifdef SKIP_ASM
/**
 * Scores the start of a board press: records the press and keeps the combo alive.
 *
 * Stores @p pressMode as the initial (+0x10) and current (+0x28) press mode, starts the press timer (+0x2C) at 0 if idle and
 * suspends the combo timer (cRiderMetrix_cancelComboChainReset).
 *
 * @param pressMode  the press (On Tour pressMode)
 * @return 0.0 (no boost change)
 */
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
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evPressEnd);
#ifdef SKIP_ASM
/**
 * Scores the end of a board press: earns the trick and starts a new one.
 *
 * Calls cRiderMetrix_earnNameAndPoints with the current rail-slide mode (+0x20) and an in-the-air flag (air time
 * +0x30 >= 0), then resets the current trick, restoring the rail mode (initial and current), rail distance (+0x24) and
 * air time.
 *
 * @return the boost earnNameAndPoints returns
 */
float cRiderMetrix::evPressEnd()
{
    float curDist = CurTrickRailslideDist;
    float airSec = CurTrickAirSec;
    int rsm = CurTrickRailslideMode;
    float powerUp = earnNameAndPoints(false, 0, rsm, 0, airSec >= 0.0f);
    this->resetCurTrick();
    InitTrickRailslideMode = rsm;
    CurTrickRailslideMode = rsm;
    CurTrickRailslideDist = curDist;
    CurTrickAirSec = airSec;
    return powerUp;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evPressPivot);
#ifdef SKIP_ASM
/**
 * Scores a pivot during a board press: half a turn of extra spin.
 *
 * Stores @p pressMode as the current press mode (+0x28) and calls cRiderMetrix_evSpin with the spin angle (+0x34) + pi.
 *
 * @param pressMode  the press mode after the pivot (On Tour pressMode)
 * @return evSpin's result (0.0)
 */
float cRiderMetrix::evPressPivot(int pressMode)
{
    CurTrickPressMode = pressMode;
    return this->evSpin(CurTrickSpinAng + 3.1415927f);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evWipeout);
#ifdef SKIP_ASM
/**
 * Scores a wipeout: counts it, loses the trick in progress and ends the combo.
 *
 * With @p flag (knocked down by another rider) Totals.NumDeaths (+0x12C) grows and HUD effect 0x2D shows; otherwise
 * Totals.NumWipeouts (+0x124) grows. cRiderMetrix_losePoints is added to Totals.TotalPointsLostToWipeouts (+0x1A0);
 * then the trick and combo are reset.
 *
 * @param flag  On Tour isFrag: the wipeout came from another rider's attack
 * @return -0.25 when a trick with points was lost, else 0.0
 */
float cRiderMetrix::evWipeout(int flag)
{
    if (flag)
    {
        (Totals.NumDeaths)++;
        addHUDfx1(45, 0, 0, 1.5f);
    }
    else
    {
        (Totals.NumWipeouts)++;
    }
    float powerLoss = 0.0f;
    Totals.TotalPointsLostToWipeouts += this->losePoints();
    if (getCurTrickPoints() > 0)
        powerLoss = -0.25f;
    this->resetCurTrick();
    this->resetComboChain();
    return powerLoss;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evWipeoutRecover);
#ifdef SKIP_ASM
/**
 * Scores getting up after a wipeout: with @p isUserRecover set shows HUD effect 33 for 1.5 s and returns a 0.1 boost.
 *
 * @param isUserRecover  set when the player recovered by input
 * @return 0.1, or 0.0 when @p isUserRecover is 0
 */
float cRiderMetrix::evWipeoutRecover(bool isUserRecover)
{
    float result;
    if (isUserRecover)
    {
        addHUDfx1(33, 0, 0, 1.5f);
        result = 0.1f;
    }
    else
        result = 0.0f;
    return result;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evHandplantStart);
#ifdef SKIP_ASM
/**
 * Scores the start of a handplant: records which one and adds its base power.
 *
 * Stores @p plant as the handplant (+0x7C), sets the air time (+0x30) to -1, zeroes the handplant hold time (+0x78), adds
 * 0.05 to the trick power (+0x14) and suspends the combo timer (cRiderMetrix_cancelComboChainReset).
 *
 * @param plant  the handplant (On Tour eTrickNameHandplant plant)
 * @return 0.0 (no boost change)
 */
float cRiderMetrix::evHandplantStart(int plant)
{
    CurTrickHandplant = plant;
    CurTrickAirSec = -1.0f;
    CurTrickHandplantHoldSec = 0.0f;
    CurTrickPower += 0.049999997f;
    cancelComboChainReset();
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evHandplantEnd);
#ifdef SKIP_ASM
/**
 * Scores the end of a handplant: earns the trick and starts a new one.
 *
 * Increments the handplant count (+0x80), calls cRiderMetrix_earnNameAndPoints with only the last flag set, resets
 * the current trick and zeroes the air time (+0x30).
 *
 * @return the boost earnNameAndPoints returns
 */
float cRiderMetrix::evHandplantEnd()
{
    CurTrickNumHandplants += 1;
    float powerUp = earnNameAndPoints(false, 0, 0, 0, true);
    this->resetCurTrick();
    CurTrickAirSec = 0.0f;
    return powerUp;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evLateSpin);
#ifdef SKIP_ASM
extern "C" void cRiderMetrix_earnName(cRiderMetrix* self, bool a, bool b, int c, int d);

/**
 * Scores a late spin: names the trick so far and restarts scoring as a late-spin trick.
 *
 * Calls cRiderMetrix_earnName with no flags. If the trick had power (+0x14 > 0): the starting stance (+0x0) becomes
 * @p isFakieInit, spin (+0x34) and flip (+0x38) angles and the pipe, rail and press starts are cleared, the hold timer (+0x40) is
 * set to -1, the late-spin flag (+0x8) set and the 3 grab slots (+0x60) zeroed. The combo timer is suspended either
 * way.
 *
 * @param isFakieInit  On Tour isFakieInit: the late spin starts fakie
 * @return 0.0 (no boost change)
 */
float cRiderMetrix::evLateSpin(bool isFakieInit)
{
    earnName(false, false, 0, 0);
    float powerUp = 0.0f;
    if (CurTrickPower > powerUp)
    {
        InitTrickIsFakie = isFakieInit;
        CurTrickSpinAng = powerUp;
        CurTrickFlipAng = powerUp;
        InitTrickIsPipe = 0;
        InitTrickRailslideMode = 0;
        InitTrickPressMode = 0;
        CurGrabHoldSec = -1.0f;
        InitTrickIsLateSpin = 1;
        MEM_fill((char*)&CurTrickGrabList, 0, 0xC);
    }
    cancelComboChainReset();
    return powerUp;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evLand);
#ifdef SKIP_ASM
/**
 * Scores a landing: earns the trick and starts the next one from the landing state.
 *
 * Landing on a rail with trick power adds 0.13 power first. Calls cRiderMetrix_earnNameAndPoints with the landing
 * arguments, resets the trick and seeds the new one: stance (+0x0), pipe (+0x4), rail mode (+0xC, and +0x20 with rail
 * distance +0x24 = 0 when on a rail), press (+0x10, and +0x28 with press time +0x2C = 0 when pressing). An uber grind
 * in progress (+0x70) survives with the uber flag set and its hold time zeroed.
 *
 * @param stance  On Tour isFakieLand: landed fakie
 * @param alternate  On Tour isPipeLand: landed in a pipe
 * @param style  the rail-slide mode landed in (On Tour rsmLand), 0 = not on a rail
 * @param flag  the press landed in (On Tour pressLand), 0 = none
 * @return the boost earnNameAndPoints returns
 */
float cRiderMetrix::evLand(bool stance, int alternate, int style, int flag)
{
    if (style != 0 && CurTrickPower > 0.0f)
    {
        CurTrickPower += 0.13f;
    }
    int saved = CurTrickUberGrind;
    float powerUp = earnNameAndPoints(stance, alternate, style, flag, false);
    this->resetCurTrick();
    InitTrickIsFakie = stance;
    InitTrickIsPipe = alternate;
    InitTrickRailslideMode = style;
    InitTrickPressMode = flag;
    if (style != 0)
    {
        CurTrickRailslideMode = style;
        CurTrickRailslideDist = 0.0f;
    }
    if (flag != 0)
    {
        CurTrickPressMode = flag;
        CurTrickPressSec = 0.0f;
    }
    if (saved != 0)
    {
        CurTrickUberGrind = saved;
        CurTrickIsUber = 1;
        CurTrickUberGrindHoldSec = 0.0f;
    }
    return powerUp;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evTakeoff);
#ifdef SKIP_ASM
/**
 * Scores a takeoff: earns the ground trick and starts the air trick.
 *
 * During an uber grind (+0x70 set) only the spin angle, rail distance (-1) and rail mode are cleared; otherwise
 * cRiderMetrix_earnNameAndPoints (earnNameAndPoints, last flag set) and cRiderMetrix_resetCurTrick run. The new trick starts from the
 * rail mode and press it left (+0xC, +0x10), the stance @p isFakieTakeoff (+0x0) and pipe flag @p isPipeTakeoff (+0x4), with air time (+0x30) 0.
 *
 * @param isFakieTakeoff  On Tour isFakieTakeoff: took off fakie
 * @param isPipeTakeoff  On Tour isPipeTakeoff: took off from a pipe
 * @return the boost earnNameAndPoints returns, or 0.0 during an uber grind
 */
float cRiderMetrix::evTakeoff(bool isFakieTakeoff, bool isPipeTakeoff)
{
    float powerUp = 0.0f;
    int curRailMode = CurTrickRailslideMode;
    int curPressMode = CurTrickPressMode;
    if (CurTrickUberGrind)
    {
        CurTrickSpinAng = powerUp;
        CurTrickRailslideDist = -1.0f;
        CurTrickRailslideMode = 0;
    }
    else
    {
        powerUp = earnNameAndPoints(false, 0, 0, 0, true);
        this->resetCurTrick();
    }
    InitTrickRailslideMode = curRailMode;
    InitTrickPressMode = curPressMode;
    InitTrickIsPipe = isPipeTakeoff;
    InitTrickIsFakie = isFakieTakeoff;
    CurTrickAirSec = 0.0f;
    return powerUp;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evAddCash);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

static inline int IsBusy119EF8()
{
    int n = *(int*)SSXApp->Game->Replay;
    return n != 0 && n < 10;
}

// The metrix's rider's AI index (cBeing::getAIIndex).
static inline int aiIndex_119EF8(cRiderMetrix* metrix)
{
    cBeing& being = *metrix->Rider;
    return being.getAIIndex();
}

// PORT: callers in this unit declare it void; the function returns 0.0f.

/**
 * Awards career money to the rider and posts the matching HUD popups.
 *
 * Does nothing for 0, or while the replay is in a playback state (State 1 to 9). Otherwise it checks the
 * earnings unlocks (queueEarningsMessages) and credits the money through the back end's reward interface
 * (cBERewardInterface_awardUserCash), both for the rider's AI index (being slot 7), then posts the total flash
 * (kHFX_CashOrPointsAdded, 0.7 s) and, by @p kind, popup kHFX_EarnTrickPointCash (kRMCS_TrickSuccess),
 * kHFX_EarnBonusCash (kRMCS_BonusCash), kHFX_EarnComboCash (kRMCS_ComboBonus, data = the combo count at +0x9C) for
 * 2.5 s or kHFX_EarnCollectible (kRMCS_Collectible, data = the amount) for 1.5 s; kRMCS_Mission posts no popup.
 *
 * @param kind    the cash source (eRiderMetrixCashSource)
 * @param amount  money to award
 * @return always 0.0
 */
// Awards trick/score metrics of the given kind and plays the matching reward popups.
float cRiderMetrix::evAddCash(eRiderMetrixCashSource kind, int amount)
{
    if (PC_HOOK_HANDLED(freeroam_cash, (int)kind, amount)) // PC: no money in a multi-rider free ride (pc/net)
        return 0.0f;
    if (amount != 0 && !IsBusy119EF8()) {
        cBERewardInterface* iface = (cBERewardInterface*)cBE::getBE()->getInterface(13);
        PC_HOOK(career_awards, aiIndex_119EF8(this), 1); // PC: co-op: the rider's own career's award targets (pc/ctm)
        queueEarningsMessages(aiIndex_119EF8(this), amount);
        iface->awardUserCash(aiIndex_119EF8(this), amount);
        PC_HOOK(career_awards, aiIndex_119EF8(this), 0);
        addHUDfx1(0x18, amount, 0, 0.7f);
        switch (kind) {
        case kRMCS_Collectible:
            addHUDfx1(49, amount, amount, 1.5f);
            break;
        case kRMCS_BonusCash:
            addHUDfx1(46, amount, 0, 2.5f);
            break;
        case kRMCS_TrickSuccess:
            addHUDfx1(47, amount, 0, 2.5f);
            break;
        case kRMCS_ComboBonus:
            addHUDfx1(0x30, amount, NumCombos, 2.5f);
            break;
        case kRMCS_Mission:
            break;
        }
    }
    return 0.0f;
}
#endif

extern const char str_Wrong_Way[];

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evAutoResetSurface__FPv);
#ifdef SKIP_ASM
/**
 * Event for an automatic rider reset: posts the "Wrong Way!" HUD message (type 0x33, 1.5 s).
 *
 * @return always 0.0
 */
float cRiderMetrix::evAutoResetSurface()
{
    addHUDfx(51, str_Wrong_Way, 1.5f, 0);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evDangerLevelChange__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing and returns 0.0.
 *
 * cRider_updateDangerLevel calls it on mMetrix when the rider's danger level changes.
 *
 * @return 0.0
 */
float cRiderMetrix::evDangerLevelChange()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evDangerFail);
#ifdef SKIP_ASM
/**
 * Does nothing and returns 0.0. Nothing in the source calls it.
 *
 * @return 0.0
 */
float cRiderMetrix::evDangerFail() {
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evMissionStart);
#ifdef SKIP_ASM
/**
 * Shows HUD effect 26 for 1 second when a mission starts.
 *
 * @return 0.0
 */
float cRiderMetrix::evMissionStart()
{
    addHUDfx1(26, 0, 0, 1.0f);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_evMissionSuccess);
#ifdef SKIP_ASM
/**
 * Scores a passed mission: shows the reward and adds it as cash.
 *
 * HUD effect 0x1B with @p amount for 1.5 s, then cRiderMetrix_evAddCash(kRMCS_Mission, @p amount).
 *
 * @param amount  the cash reward (On Tour money)
 * @return 0.0 (no boost change)
 */
float cRiderMetrix::evMissionSuccess(int amount)
{
    addHUDfx1(27, amount, 0, 1.5f);
    evAddCash(kRMCS_Mission, amount);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_earnName);
#ifdef SKIP_ASM
/**
 * Names the trick so far without banking its points, paying any monster-trick bonus into the trick power.
 *
 * When cRiderMetrix_buildTrickName gives a name: a monster-trick bonus from cRiderMetrix_checkForMonsterTrick adds bonus / 10000 to the
 * trick power (+0x14), shows HUD effect 0x32 and plays the monster-combo sound; then cRiderMetrix_addTrick announces
 * it, as a repeat when cRiderMetrix_addToHistory finds it in the trick history.
 *
 * @param stance  On Tour isFakieLand: landed fakie
 * @param alternate  On Tour isPipeLand: landed in a pipe
 * @param style  the rail-slide mode landed in (On Tour rsmLand)
 * @param flag  the press landed in (On Tour pressLand)
 */
void cRiderMetrix::earnName(bool stance, bool alternate, int style, int flag)
{
    tTrickNameDef idv;
    tTrickNameDef* id = &idv;
    if (this->buildTrickName(*id, stance, alternate, style, flag) != 0)
    {
        int pts = this->checkForMonsterTrick(*id);
        if (pts > 0)
        {
            CurTrickPower += pts * 0.0001f;
            addHUDfx1(50, pts, 0, 1.5f);
            cAudioInterface_bxAudio()->LandedMonsterCombo(Rider);
        }
        this->addTrick(id, this->addToHistory(id) > 0);
    }
}
#endif

// cBENewRaceInterface_newRace's game mode and path as bytes (see sGameSettings_119608 above for why).
struct sGameSettings {
    char pad_0x00[0x48];
    signed char eventKind; // 0x48: cBERaceDB::cGameMode
    signed char gameType;  // 0x49: cBERaceDB::cGamePath
};
extern sGameSettings cBENewRaceInterface_newRaceSettings __asm__("cBENewRaceInterface_newRace");

extern "C" bool cRiderMetrix_buildTrickName(cRiderMetrix* self, tTrickNameDef* id, bool stance, int alternate,
                                            int style, int flag);
extern "C" int cRiderMetrix_checkForMonsterTrick(cRiderMetrix* self, tTrickNameDef* id);

// Rounds whole degrees to the nearest multiple of 180.
static inline int func_roundDegrees(int deg)
{
    int r = deg % 180;
    if (r < -90) {
        return deg - r - 180;
    }
    if (r > 90) {
        return deg - r + 180;
    }
    return deg - r;
}

// Trick landing commit: names and scores the trick that just ended, updates
// the run statistics and the combo, and returns the meter delta.
//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_earnNameAndPoints);
#ifdef SKIP_ASM
/**
 * Ends the trick in progress: names it, banks its points and statistics into the run totals and shows the result.
 *
 * Clears the live trick HUD effects and does nothing more once the race is over (cAI_isRaceFinished). With trick
 * points: names the trick (cRiderMetrix_buildTrickName), adds any monster bonus, announces it (cRiderMetrix_addTrick)
 * and divides points and boost by 1 + its repeats in the trick history (cRiderMetrix_addToHistory). The result goes
 * into Totals: TotalPoints (+0x198), TotalStylePoints (+0x19C), NumTricksLanded (+0x110), the trick-level counts, best
 * trick (+0x18C, with its name at +0x190), spin and flip degrees, grab time, ubers and the air/grab/rail/plant records;
 * the combo chain grows (cRiderMetrix_addToComboChain). It then shows HUD effects 0x23 (0x24 for a repeat) and 0x18, or
 * in free ride (cBENewRaceInterface_newRace cGameMode kGAMEMODE_FREERIDE, cGamePath kGAMEPATH_WORLDCIRCUIT) pays cash
 * via cRiderMetrix_evAddCash(kRMCS_TrickSuccess, min(total / 500, 20)). Unless a rail or press continues the line, the
 * combo gets at least 1.5 s more (cRiderMetrix_delayComboChainReset).
 *
 * @param stance  On Tour isFakieLand: landed fakie
 * @param alternate  On Tour isPipeLand: landed in a pipe
 * @param style  the rail-slide mode landed in (On Tour rsmLand)
 * @param flag  the press landed in (On Tour pressLand)
 * @param takeoff  On Tour isTakeoff: called from a takeoff rather than a landing
 * @return the boost the trick earns (cRiderMetrix_getCurTrickPower divided by 1 + repeats), 0.0 without points
 */
float cRiderMetrix::earnNameAndPoints(bool stance, int alternate, int style, int flag, bool takeoff)
{
    tTrickNameDef id;
    float delta;
    int valid;
    int repeats;
    int divisor;
    int pending;
    int grade;
    int inverted;
    int points;
    int total;
    int spin;
    int flip;
    int career;

    this->removeHUDfx(1);
    this->removeHUDfx(2);
    this->removeHUDfx(4);
    this->removeHUDfx(0x1c);
    this->removeHUDfx(29);
    this->removeHUDfx(0x1e);
    this->removeHUDfx(0x1f);
    this->removeHUDfx(0x20);

    if (SSXApp->Game->AI->isRaceFinished()) {
        return 0.0f;
    }

    valid = this->buildTrickName(id, stance, alternate, style, flag);
    delta = 0.0f;
    if (this->getCurTrickPoints() > 0) {
        repeats = 0;
        if (valid) {
            int bonus = this->checkForMonsterTrick(id);
            if (bonus > 0) {
                CurTrickPower += (float)bonus * 0.0001f;
                addHUDfx1(50, bonus, 0, 1.5f);
                cAudioInterface_bxAudio()->LandedMonsterCombo(Rider);
            }
            repeats = this->addToHistory(&id);
            this->addTrick(&id, repeats > 0);
        }
        divisor = repeats + 1;
        pending = this->getCurTrickPoints();
        points = this->getCurTrickPointsWithMult();
        grade = calcTrickLevel(pending);
        inverted = this->getCurTrickStyleSubPoints();
        addToComboChain(pending / divisor);
        delta = this->getCurTrickPower() / (float)divisor;

        points /= divisor;
        points -= points % 10;
        Totals.TotalPoints += points + inverted;
        Totals.TotalStylePoints += inverted;
        Totals.NumTricksLanded += 1;
        Totals.TricksAtLevel[grade]++;

        if (Totals.BestTrickPoints < pending) {
            Totals.BestTrickPoints = pending;
            Totals.BestTrick = id;
        }

        spin = func_roundDegrees((int)(CurTrickSpinAng * 57.295776f));
        flip = func_roundDegrees((int)(CurTrickFlipAng * 57.295776f));
        Totals.SpinDegs += abs(spin);
        Totals.FlipDegs += abs(flip);
        Totals.GrabTime += CurTrickTotalGrabHoldSec;
        Totals.NumGrabs += CurTrickNumGrabs;
        Totals.NumHandplants += CurTrickNumHandplants;

        if (CurTrickNumUbers > 0) {
            cAudioInterface_bxAudio()->LandedUberTrick(Rider, CurTrickNumUbers, Totals.NumUberTricks);
        }

        Totals.NumUberTricks += CurTrickNumUbers;
        Totals.NumSuperUberTricks += CurTrickNumSuperUbers;
        Totals.NumUberGrindTricks += CurTrickNumUberGrinds;
        Totals.BiggestAirTime = MaxOf(CurTrickAirSec, *(float*)((char*)this + 332));
        Totals.BiggestGrabTime = MaxOf(CurTrickMaxGrabHoldSec, *(float*)((char*)this + 336));
        Totals.BiggestRailDist = MaxOf(CurTrickRailslideDist, *(float*)((char*)this + 340));
        Totals.BiggestHandplantTime = MaxOf(CurTrickHandplantHoldSec, *(float*)((char*)this + 344));
        Totals.TotalPoints += CurTrickBonusPoints;
        total = points + CurTrickBonusPoints + inverted;

        cBE::getBE()->getInterface(0);
        // free ride in Conquer the Mountain pays the career instead of the HUD
        career = cBENewRaceInterface_newRaceSettings.eventKind == kGAMEMODE_FREERIDE
                 && cBENewRaceInterface_newRaceSettings.gameType == kGAMEPATH_WORLDCIRCUIT;
        if (!career) {
            if (repeats > 0) {
                addHUDfx1(36, total, grade, 2.5f);
            } else {
                addHUDfx1(35, total, grade, 2.5f);
            }
            addHUDfx1(0x18, total, 0, 0.7f);
        } else {
            int amount = total / 500;
            if (amount > 20) {
                amount = 20;
            }
            evAddCash(kRMCS_TrickSuccess, amount);
        }
    }

    if (!takeoff) {
        if (style != 0 || flag != 0) {
            return delta;
        }
    } else if (CurTrickRailslideMode != 0 || CurTrickPressMode != 0) {
        return delta;
    }
    if (CurTrickPower > 0.0f || ComboResetDelay < 0.0f) {
        delayComboChainReset(1.5f);
    }
    return delta;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_losePoints);
#ifdef SKIP_ASM
/**
 * Shows the points a wipeout or reset throws away and returns the lost trick points.
 *
 * Trick points (cRiderMetrix_getCurTrickPoints) replace effect 1 with 'lost' effect 0x25; combo points (+0xA0) replace effect 3 with
 * 0x27; pending bonus (+0x84) plus style points (cRiderMetrix_getCurTrickStyleSubPoints) clear effects 2 and 0x1C-0x20 and show 0x28. Effect 4
 * is removed. Nothing is subtracted from the totals here.
 *
 * @return the trick points lost (cRiderMetrix_getCurTrickPoints)
 */
int cRiderMetrix::losePoints()
{
    int n = getCurTrickPoints();
    if (n > 0)
    {
        removeHUDfx(1);
        addHUDfx1(37, n, 0, 1.5f);
    }
    if (ComboPoints > 0)
    {
        removeHUDfx(3);
        addHUDfx1(39, ComboPoints, 0, 1.5f);
    }
    int total = CurTrickBonusPoints + getCurTrickStyleSubPoints();
    if (total > 0)
    {
        removeHUDfx(2);
        removeHUDfx(29);
        removeHUDfx(0x1C);
        removeHUDfx(0x1E);
        removeHUDfx(0x1F);
        removeHUDfx(0x20);
        addHUDfx1(40, total, 0, 1.5f);
    }
    removeHUDfx(4);
    return n;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_buildTrickName);
#ifdef SKIP_ASM
/**
 * Builds the name record of the trick in progress from its spins, flips, grabs and landing.
 *
 * Zeroes the 8-byte name (On Tour tTrickNameDef) and packs its bit fields from the trick state: uber grind and rail
 * mode, takeoff and landing stance and pipe flags, spin and flip counts rounded from the angles (+0x34, +0x38), up to 3
 * grabs (+0x60), handplant (+0x7C) and press, using the tables gKickerSpecial / gWallSpecial.
 *
 * @param vid  receives the trick name (On Tour tTrickNameDef &tn)
 * @param stance  On Tour isFakieLand: landed fakie
 * @param alternate  On Tour isPipeLand: landed in a pipe
 * @param style  the rail-slide mode landed in (On Tour rsmLand)
 * @param flag  the press landed in (On Tour pressLand)
 * @return nonzero when the trick has a name
 */
bool cRiderMetrix::buildTrickName(tTrickNameDef& vid, bool stance, int alternate, int style, int flag)
{
    cRiderMetrix* self = this;
    tTrickNameDef* id = &vid;
    int spinDeg;
    int flipDeg;
    int flips;
    int spins;
    int cnt;
    int n;
    int idx;
    int fidx;

    MEM_fill(id, 0, 8);
    if (self->CurTrickUberGrind != 0) {
        id->rail = self->InitTrickRailslideMode;
        id->uberGrind = self->CurTrickUberGrind;
        if (style != 0) {
            id->land = 3;
        }
        return true;
    }
    if (self->InitTrickIsFakie != 0) {
        self->CurTrickSpinAng = -self->CurTrickSpinAng;
    }
    if (self->CurTrickRailslideMode == kRSM_BS) {
        self->CurTrickFlipAng = -self->CurTrickFlipAng;
    }
    spinDeg = func_roundDegrees((int)(self->CurTrickSpinAng * 57.295776f));
    flipDeg = func_roundDegrees((int)(self->CurTrickFlipAng * 57.295776f));
    flips = abs(flipDeg / 360);
    spins = abs(spinDeg / 180);
    if (self->CurTrickPressMode != 0) {
        int nameCode;
        if (spins >= 2) {
            if (spins < 12) {
                if (spins >= 6) nameCode = 14; else nameCode = 13;
            } else {
                nameCode = 15;
            }
            id->press = nameCode;
        } else if (spins == 1 && self->CurTrickPressSec >= 3.0f) {
            if (self->CurTrickPressMode == spins) {
                if (self->CurTrickPressSec < 12.0f) {
                    if (self->CurTrickPressSec < 9.0f) {
                        if (self->CurTrickPressSec >= 6.0f) nameCode = 7; else nameCode = 5;
                    } else nameCode = 9;
                } else nameCode = 11;
            } else {
                if (self->CurTrickPressSec < 12.0f) {
                    if (self->CurTrickPressSec < 9.0f) {
                        if (self->CurTrickPressSec >= 6.0f) nameCode = 8; else nameCode = 6;
                    } else nameCode = 10;
                } else nameCode = 12;
            }
            id->press = nameCode;
        } else {
            if (self->CurTrickPressMode == kPM_Nose) {
                id->press = self->CurTrickRailslideMode ? 3 : 1;
            } else {
                id->press = self->CurTrickRailslideMode == 0 ? 2 : 4;
            }
            id->railSpin = spins < 11 ? spins : 10;
        }
        return true;
    }
    if (self->CurTrickRailslideMode != 0) {
        if (self->CurTrickRailslideDist <= 50.0f) {
            id->rail = 5;
        } else {
            id->rail = self->CurTrickRailslideMode;
            id->railSpin = spins < 11 ? spins : 10;
            if (self->Rider->IsGoofyStance != 0) {
                if (self->CurTrickRailslideMode == kRSM_Riding) {
                    id->rail = 2;
                } else if (self->CurTrickRailslideMode == kRSM_Fakie) {
                    id->rail = 1;
                }
            }
        }
        return true;
    }
    idx = spins;
    fidx = flips;
    cnt = 0;
    while (flips > 0 && spins >= 3) {
        flips--;
        spins -= 3;
        cnt++;
    }
    flips = fidx;
    spins = idx;
    if (spinDeg > 0 || spins >= 15) {
        idx = spins + 14;
    }
    if (flipDeg < 0 || flips >= 6) {
        fidx = flips + 5;
    }
    for (n = 0; n < 3 && self->CurTrickGrabList[n] != 0; n++) {
    }
    if (self->InitTrickPressMode == kPM_Nose) {
        id->takeoff = 5;
    } else if (self->InitTrickPressMode == kPM_Tail) {
        id->takeoff = 6;
    } else if (self->InitTrickRailslideMode != 0) {
        if (self->InitTrickIsFakie != 0) {
            id->takeoff = 3;
        } else {
            id->takeoff = 2;
        }
    } else if (self->InitTrickIsLateSpin != 0) {
        id->takeoff = 4;
    } else if (self->InitTrickIsFakie != 0) {
        id->takeoff = 1;
    }
    if (idx < 29 && fidx < 11) {
        if (self->InitTrickIsPipe != 0 && alternate != 0) {
            id->special = gWallSpecial[idx][fidx];
        } else {
            id->special = gKickerSpecial[idx][fidx];
        }
    } else {
        MEM_fill(id, 0, 8);
        id->special = 1;
        return true;
    }
    if (id->special == 0) {
        if (spins > 0) {
            if (spinDeg > 0) {
                id->orient = 2;
            } else {
                id->orient = 1;
            }
        }
        if (flips == 0) {
            id->spin = spins;
        }
        id->reps = flips;
        if (flips > 0) {
            if (cnt > 0 && cnt == flips) {
                if (self->CurTrickFlipAng > 0.0f) {
                    id->flip = 4;
                } else {
                    id->flip = 3;
                }
            } else {
                if (self->CurTrickFlipAng > 0.0f) {
                    id->flip = 1;
                } else {
                    id->flip = 2;
                }
            }
        }
    }
    if (flips > 0 && spins != flips * 3 && spins < 15) {
        id->postSpin = spins;
    }
    if (flag == kPM_Nose) {
        id->land = 4;
    } else if (flag == kPM_Tail) {
        id->land = 5;
    } else if (style != 0) {
        id->land = 3;
    } else if (id->special == 0 && (cnt == 0 || id->postSpin != 0)) {
        if (stance != 0 && self->InitTrickIsFakie == 0) {
            id->land = 2;
        } else if (spins == 0 && flips == 0 && n > 0) {
            id->land = 1;
        }
    }
    if (n > 0) {
        id->grab = self->CurTrickGrabList[0];
        if (n >= 2) {
            id->toLate = 1;
            if (n == 2) {
                id->lateGrab = self->CurTrickGrabList[1];
            } else {
                id->lateGrab = 1;
            }
        }
    }
    if (self->CurTrickHandplant != 0) {
        id->handplant = self->CurTrickHandplant;
    }
    return flips > 0 || spins > 0 || n > 0 || self->CurTrickHandplant != 0;
}
#endif

//100%
INCLUDE_ASM("ai/ridermetrix", cRiderMetrix_checkForMonsterTrick);
#ifdef SKIP_ASM
/**
 * Checks whether the trick is one of the named monster tricks and, if so, renames it and returns its bonus.
 *
 * Compares 7 bit fields of @p id with each of the 24 gMonsterComboTable entries; the first match clears the name and
 * keeps only that entry's grade, which names the monster trick.
 *
 * @param id  the trick name (On Tour tTrickNameDef &tn); replaced on a match
 * @return the monster trick's bonus points, or 0
 */
int cRiderMetrix::checkForMonsterTrick(tTrickNameDef& id)
{
    tTrickNameDef* trick = &id;
    tMonsterTrick* comboEntry = gMonsterComboTable;
    for (int i = 0; i < 24; i++, comboEntry++)
    {
        if (trick->orient != comboEntry->reqOrient) continue;
        if (trick->spin != comboEntry->reqSpin) continue;
        if (trick->reps != comboEntry->reqReps) continue;
        if (trick->flip != comboEntry->reqFlip) continue;
        if (trick->postSpin != comboEntry->reqPostSpin) continue;
        if (trick->grab != comboEntry->reqGrab) continue;
        if (trick->lateGrab != comboEntry->reqLateGrab) continue;
        MEM_fill(&id, 0, 8);
        trick->monster = comboEntry->id;
        return comboEntry->points;
    }
    return 0;
}
#endif
