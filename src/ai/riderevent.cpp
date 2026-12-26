#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "pc_hook.h"
#include "ai/riderhandler.h"
#include "be/beintoption.h"
#include "animation/animsequencer.h"
#include "animation/animmodel.h"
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
#include "ai/ridermetrix.h"
#include "main/gamemode.h"
#include "bx/math3d.h"
#include "be/beintnewrace.h"
#include "be/be.h"
#include "be/beintaggression.h"
#include "be/beintbagt.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "be/beintstat.h"
#include "replay/replay.h"
#include "be/bedbprofile.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "sound/audiointerface.h"

//100%
INCLUDE_ASM("ai/riderevent", flagEventReaction__6cRider13eReactionTypef);
#ifdef SKIP_ASM
/**
 * Flags a rider reaction (positive, uber, negative...) to show for a while, or clears it.
 *
 * With @p mode 0 (On Tour kREACT_None) ReactionEventType (+0x358) is cleared and ReactionEventTick (+0x354) set to -1. Otherwise
 * ReactionEventType = @p mode and ReactionEventTick = AITick (AITick) + (int)(@p forceDelaySec * 60), so the reaction lasts @p forceDelaySec seconds
 * of 60 Hz ticks. On Tour's eReactionType: 1 Pos, 2 UberPos, 3 EarnComboPos, 4 Neg, 5 UberOn, 6 UberOff.
 *
 * @param mode  the reaction (On Tour eReactionType react); 0 clears it
 * @param forceDelaySec  how long it lasts, in seconds (On Tour forceDelaySec)
 */
void cRider::flagEventReaction(eReactionType mode, float forceDelaySec)
{
    int reactionTick;
    if (mode == kREACT_None)
    {
        reactionTick = -1;
        ReactionEventType = 0;
    }
    else
    {
        int frames = (int)(forceDelaySec * 60.0f);
        reactionTick = AITick() + frames;
        ReactionEventType = mode;
    }
    ReactionEventTick = reactionTick;
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventBoostPowerUp__6cRiderif);
#ifdef SKIP_ASM
extern "C" void BoostBar__9cSSXAudioP6cRider(void* mgr, void* rider, float cur, float amt);

static inline float clamp_10E098(float v, float lo, float hi)
{
    if (v >= lo) return MinOf(v, hi);
    return lo;
}

/**
 * Adds an amount to the rider's boost meter (+0x2F8, kept in 0-1) and handles the uber unlock at a full
 * meter.
 *
 * Does nothing in kBOOST_Off (mBoostMode) or for a zero amount. A gain first calls a BE stat getter
 * (cBEStatInterface::getTrickAttrib, result unused) and is dropped unless @p mask shares a bit with mBoostSourceMask.
 * It notifies the audio system (cSSXAudio::BoostBar), then clamps. A gain that fills the meter with uber enabled
 * (mUberFlags) shows HUD message 5 when mUberTimer is 0, raises an mUberLevel of 0 or less by one and, at levels 1-9,
 * makes mUberTimer at least 20; a loss below eUS_SuperUberMax stops mUberTimer.
 *
 * @param mask  boost source flags (On Tour powerSourceFlags), tested against mBoostSourceMask for a gain
 * @param amt  amount to add, negative to drain (On Tour powerUp)
 */
void cRider::flagEventBoostPowerUp(int mask, float amt)
{
    if (mBoostMode == kBOOST_Off)
        return;
    float floatZero = 0.0f;
    if (amt == floatZero)
        return;
    if (amt > floatZero)
    {
        ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getTrickAttrib(mAIIndex, mStatsIndex);
        if ((mask & mBoostSourceMask) == 0)
            return;
    }
    BoostBar__9cSSXAudioP6cRider(cAudioInterface::bxAudio(), this, BoostPowerBar, amt);
    BoostPowerBar = clamp_10E098(BoostPowerBar + amt, floatZero, 1.0f);
    if (BoostPowerBar == 1.0f && amt > floatZero && mUberFlags != 0)
    {
        if (mUberTimer == floatZero)
            this->flagEventReaction(kREACT_UberOn, floatZero);
        if (mUberLevel <= 0)
            mUberLevel += 1;
        if (mUberLevel >= 1 && mUberLevel <= 9)
        {
            mUberTimer = MaxOf(mUberTimer, 20.0f);
        }
    }
    else if (amt < 0.0f && mUberLevel < eUS_SuperUberMax)
    {
        mUberTimer = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventBump__6cRiderP6cRider);
#ifdef SKIP_ASM
/**
 * Reacts to a light bump from another rider: collision sound and a mild aggression event.
 *
 * Plays the rider-collision sound (cSSXAudio::RiderCollision, On Tour cSSXAudio::RiderCollision) and cSSXAudio::SpeakRiderHit(audio, attacker,
 * self, 1, 0), then reports aggression behaviour 0 (kAGG_MILDCONTACT) from @p attacker against @p self to cBEAggressionInterface::applyAggression (On Tour
 * cBEAggressionInterface::applyAggression). Each rider's id comes from its cBeing vtable (+0x6C0) slot 7 (On Tour
 * cBeing::getAIIndex).
 *
 * @param attacker  the rider that did the bumping (On Tour attacker)
 */
void cRider::flagEventBump(cRider* attacker)
{
    cAudioInterface::bxAudio()->RiderCollision(this, attacker);
    cAudioInterface::bxAudio()->SpeakRiderHit(attacker, this, 1, 0);
    cBEAggressionInterface* agg = (cBEAggressionInterface*)cBEAggressionInterface_getThis();
    int rb = attacker->getAIIndex();
    agg->applyAggression(rb, getAIIndex(), kAGG_MILDCONTACT);
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventBumpKnockdown__6cRiderP6cRider);
#ifdef SKIP_ASM
/**
 * Reacts to a bump from another rider that knocked this one down: collision sound and a moderate aggression event.
 *
 * As cRider::flagEventBump, but cSSXAudio::SpeakRiderHit gets (attacker, self, 1, 1) and the aggression behaviour passed to
 * cBEAggressionInterface::applyAggression (On Tour cBEAggressionInterface::applyAggression) is 1 (kAGG_MODCONTACT).
 *
 * @param attacker  the rider that did the bumping (On Tour attacker)
 */
void cRider::flagEventBumpKnockdown(cRider* attacker)
{
    cAudioInterface::bxAudio()->RiderCollision(this, attacker);
    cAudioInterface::bxAudio()->SpeakRiderHit(attacker, this, 1, 1);
    cBEAggressionInterface* agg = (cBEAggressionInterface*)cBEAggressionInterface_getThis();
    int rb = attacker->getAIIndex();
    agg->applyAggression(rb, getAIIndex(), kAGG_MODCONTACT);
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventPunch__6cRiderP6cRider);
#ifdef SKIP_ASM
/**
 * Reacts to a punch from another rider: punch sound and a hard-contact aggression event.
 *
 * Plays cSSXAudio::Punch(audio, attacker, self) and cSSXAudio::SpeakRiderHit(audio, attacker, self, 0, 0), then reports aggression
 * behaviour 2 (kAGG_HARDCONTACT) from @p attacker against @p self to cBEAggressionInterface::applyAggression (On Tour
 * cBEAggressionInterface::applyAggression), the ids from each rider's cBeing vtable slot 7.
 *
 * @param attacker  the rider that threw the punch (On Tour attacker)
 */
void cRider::flagEventPunch(cRider* attacker)
{
    cAudioInterface::bxAudio()->Punch(attacker, this);
    cAudioInterface::bxAudio()->SpeakRiderHit(attacker, this, 0, 0);
    cBEAggressionInterface* agg = (cBEAggressionInterface*)cBEAggressionInterface_getThis();
    int rb = attacker->getAIIndex();
    agg->applyAggression(rb, getAIIndex(), kAGG_HARDCONTACT);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/riderevent", flagEventPunchKnockdown__6cRiderP6cRider);
#ifdef SKIP_ASM
/**
 * Reacts to a punch that knocked this rider down: sounds, the harshest aggression event and a frag reward for the
 * attacker.
 *
 * Plays cSSXAudio::Punch(attacker, self), cSSXAudio::SpeakRiderHit(audio, attacker, self, 0, 1) and cSSXAudio::KnockdownSFX for the
 * attacker, reports aggression behaviour 3 (kAGG_BERTUZZI) to cBEAggressionInterface::applyAggression, then gives the attacker
 * cRider::flagEventBoostPowerUp(attacker, 2, ...) with the boost from its metrix's cRiderMetrix::evFrag (On Tour
 * cRiderMetrix::evFrag). The prototype here declares flagEventBoostPowerUp as (rider, int, float): the float goes in
 * $f12, so the call is the same as On Tour's (float powerUp, int powerSourceFlags).
 *
 * @param attacker  the rider that threw the punch (On Tour attacker); it earns the frag
 */
void cRider::flagEventPunchKnockdown(cRider* attacker)
{
    cAudioInterface::bxAudio()->Punch(attacker, this);
    cAudioInterface::bxAudio()->SpeakRiderHit(attacker, this, 0, 1);
    cAudioInterface::bxAudio()->KnockdownSFX(attacker);
    cBEAggressionInterface* agg = (cBEAggressionInterface*)cBEAggressionInterface_getThis();
    int rb = attacker->getAIIndex();
    agg->applyAggression(rb, getAIIndex(), kAGG_BERTUZZI);
    attacker->flagEventBoostPowerUp(2, attacker->mMetrix->evFrag());
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", cRider_flagEventPathCheckpoint);
#ifdef SKIP_ASM
/**
 * Handles the rider passing a path checkpoint: scores it in checkpoint events.
 *
 * Copies +0xEC into +0xE8 first. Then, unless the rules word D_005308D0 has bit 9 set (On Tour
 * cBERules::getNoCheckPoints) and only while the new-race game event (newRace.cGameEvent) is kGAMEEVENT_SLOPESTYLE,
 * calls cRiderMetrix::evCheckpoint
 * (On Tour cRiderMetrix::evCheckpoint) on the rider's metrix (+0x790) with the checkpoint's first word (On Tour
 * tPathCheckpoint::TimeBonusSec).
 *
 * @param checkpoint  the checkpoint passed (On Tour tPathCheckpoint *cp): time bonus in seconds, then distance left
 */
void cRider::flagEventPathCheckpoint(int* checkpoint)
{
    PrevRanking = RaceRanking;
    if (((cBERules_mRules.MyRules.Flags >> 9) & 1) == 0)
    {
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_SLOPESTYLE)
        {
            mMetrix->evCheckpoint(*checkpoint);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventPathEvent__6cRiderPC14tPathEventNodebT2);
#ifdef SKIP_ASM
extern "C" int* getLocation__C19cBENewRaceInterface(void* iface);

static inline int state_0010E5D8() { return cBENewRaceInterface_newRace.cGameMode; }


/**
 * Handles a track-path event the rider reached: the finish line ends its race, a chapter marker tags the replay.
 *
 * A finish event (PE_FinishLine) counts when the game mode (cBENewRaceInterface_newRace.cGameMode) is kGAMEMODE_RACE to
 * kGAMEMODE_HALFPIPE, or kGAMEMODE_TIMECHALLENGE / kGAMEMODE_PNTSCHALLENGE with the game-mode manager's +0x98 set (On
 * Tour isLastHeat), or the location is kLOCATION_BRA2 or kLOCATION_ASS1 to kLOCATION_EHP3, or a game path is set; then
 * a rider not yet past the line (mFinishTime < 0) gets cRider::doFinishEvent. A chapter event (PE_Chapter) calls
 * cReplay::eventChapter on the game's replay with the rider's id (cBeing vtable slot 7) and the event's Arg.
 *
 * @p isPrev and @p isCur (On Tour isPrev/isCur) are not read.
 *
 * @param pathEvent  the path event node (On Tour tPathEventNode *ev)
 * @param isPrev  On Tour isPrev; unused
 * @param isCur  On Tour isCur; unused
 */
void cRider::flagEventPathEvent(const tPathEventNode* pathEvent, bool isPrev, bool isCur)
{
    void* iface = cBE::getBE()->getInterface(0);
    cGameModeMan* gameModeMan = SSXApp->GameModeMan;
    int location = *getLocation__C19cBENewRaceInterface(iface);
    int shouldTriggerFinishLine = 0;
    if (state_0010E5D8() == kGAMEMODE_RACE || state_0010E5D8() == kGAMEMODE_SLOPESTYLE
        || state_0010E5D8() == kGAMEMODE_HALFPIPE || state_0010E5D8() == kGAMEMODE_BIGAIR
        || (state_0010E5D8() == kGAMEMODE_TIMECHALLENGE && gameModeMan->bIsLastHeat != 0)
        || (state_0010E5D8() == kGAMEMODE_PNTSCHALLENGE && gameModeMan->bIsLastHeat != 0)
        || location == kLOCATION_ASS1 || location == kLOCATION_DSS2 || location == kLOCATION_ESS3
        || location == kLOCATION_ABA1 || location == kLOCATION_CBA2 || location == kLOCATION_EBA3
        || location == kLOCATION_BHP1 || location == kLOCATION_CHP2 || location == kLOCATION_EHP3
        || location == kLOCATION_BRA2
        || cBENewRaceInterface_newRace.cGamePath != 0)
        shouldTriggerFinishLine = 1;
    PC_HOOK(freeroam_finish, this, pathEvent->Type, &shouldTriggerFinishLine); // PC: finish zones (pc/net)
    if (pathEvent->Type == PE_FinishLine && shouldTriggerFinishLine != 0)
    {
        int ok = mFinishTime >= 0.0f;
        if (!ok)
            doFinishEvent();
    }
    if (pathEvent->Type == PE_Chapter)
    {
        cReplay* tgt = SSXApp->Game->Replay;
        tgt->eventChapter(getAIIndex(), pathEvent->Arg);
    }
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventSpeedBoost__6cRiderf);
#ifdef SKIP_ASM
/**
 * Adds time to the rider's speed power-up boost and plays the boost icon sound.
 *
 * mPowerUpBoostTimer (+0x2E8) += @p amount, then cSSXAudio::PlayIconSound(audio, 0, self, 1.0f) (On Tour icon type 0;
 * flagEventTrickBoost uses 1) and cSSXAudio::SpeakArcadeBoost(audio, self, 1), which On Tour's version lacks. Virtual (cRider vtable
 * entry 13 in the kRiderVt_* numbering, after initForMission); no direct callers.
 *
 * @param amount  seconds of boost to add (On Tour sec)
 */
void cRider::flagEventSpeedBoost(float amount)
{
    mPowerUpBoostTimer += amount;
    cAudioInterface::bxAudio()->PlayIconSound(keIcon_SpeedBoost, this, 1.0f);
    cAudioInterface::bxAudio()->SpeakArcadeBoost(this, 1);
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventTrickBoost__6cRiderf);
#ifdef SKIP_ASM
/**
 * Adds @p amount to the rider's mPowerUpTrickTimer and plays the icon sound for type 1.
 *
 * Also calls cSSXAudio::SpeakArcadeBoost with 2 on the sound system. A cRider virtual (it is in six rider vtables).
 *
 * @param amount  the time to add
 */
void cRider::flagEventTrickBoost(float amount)
{
    mPowerUpTrickTimer += amount;
    cAudioInterface::bxAudio()->PlayIconSound(keIcon_TrickBoost, this, 1.0f);
    cAudioInterface::bxAudio()->SpeakArcadeBoost(this, 2);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/riderevent", flagEventTrickMultiplier__6cRiderf);
#ifdef SKIP_ASM
/**
 * Handles a collected multiplier icon: in MS_Air and MS_Railslide hands it to the rider metrix and plays its sound.
 *
 * In those states it calls cRider::flagEventBoostPowerUp with source mask 4 and the boost returned by cRiderMetrix::evCollectMultiplier (the
 * metrix's multiplier handler, which returns 0), then cSSXAudio::PlayIconSound with type 2 (multiplier) and @p value. A
 * cRider virtual (it is in six rider vtables).
 *
 * @param value  the multiplier
 */
void cRider::flagEventTrickMultiplier(float value)
{
    if (getMotionState() == MS_Air || getMotionState() == MS_Railslide)
    {
        flagEventBoostPowerUp(4, mMetrix->evCollectMultiplier(value));
        cAudioInterface::bxAudio()->PlayIconSound(keIcon_TrickMultiplier, this, value);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/riderevent", flagEventAddPoints__6cRideri);
#ifdef SKIP_ASM
/**
 * Adds trick points to the rider: the metrix's points handler (cRiderMetrix::evAddPoints) and the icon sound for type
 * 3.
 *
 * cRiderMetrix::evAddPoints adds the points to the score; its result (0) goes to cRider::flagEventBoostPowerUp with
 * source mask 0x10.
 *
 * @param points  the points to add
 */
void cRider::flagEventAddPoints(int points)
{
    flagEventBoostPowerUp(0x10, mMetrix->evAddPoints(points));
    cAudioInterface::bxAudio()->PlayIconSound(keIcon_Points, this, 1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", cRider_flagEventLand);
#ifdef SKIP_ASM
// cRider::flagEventBoostPowerUp takes (mask, amount); the retail code here sets the amount up first, which this order
// reproduces (on the PS2 the float travels in $f12 either way). The host passes the definition's order.
#ifdef HOST
static inline void cRider_flagEventBoostPowerUp_fi(void* self, float amount, int mask)
{
    static_cast<cRider*>(self)->flagEventBoostPowerUp(mask, amount);
}
#else
void cRider_flagEventBoostPowerUp_fi(void*, float, int) __asm__("flagEventBoostPowerUp__6cRiderif");
#endif /* HOST */


/**
 * Handles the rider landing: scores the trick, updates the uber meter, reacts, boosts and plays the landing sound.
 *
 * Takes the metrix totals before and after cRiderMetrix_evLand (On Tour cRiderMetrix::evLand(riding switch =
 * IsRidingFakie != IsGoofyStance, @p isPipe, @p rsm, @p pressMode)), whose result is the boost earned, and logs the
 * landing to the replay (cReplay::eventLand with mAIIndex and the metrix stats at +0xFC). Uber tricks landed
 * (Totals.NumUberTricks, metrix +0x114, grew) raise mUberLevel by that many, capped at eUS_SuperUberMax; reaching it
 * sets mUberTimer to 60.
 *
 * cRiderHandler::recordSprayBurst (rider-handler landing effect) gets the intersection's position/normal, its surface (+0x4C) and @p speed. A
 * local rider (cBeing vtable slot 8, isHuman) gets a reaction through cRider::flagEventReaction: 3 (EarnComboPos) when the
 * combo-link count (+0x134) grew, 2 (UberPos) when an uber trick landed, else 1 (Pos) when cBEStatInterface::shouldCelebrateTrick (On Tour
 * cBEStatInterface::shouldCelebrateTrick) agrees for the points gained (Totals.TotalPoints, +0x198). Then
 * cRider::flagEventBoostPowerUp(boost, 1), a positive boost clears mPowerUpTrickTimer, vtable slot 17 (vibrationBump)
 * rumbles with @p speed / 2, and cSSXAudio::Land (On Tour cSSXAudio::Land) plays the landing.
 *
 * @param isPipe  On Tour isPipe: landing in a half-pipe
 * @param rsm  On Tour eRailslideMode rsm: the rail-slide mode landed in
 * @param pressMode  On Tour ePressMode: the board press held on landing
 * @param evt  the ground intersection landed on (On Tour tIntersectInfo): position, normal, surface at +0x4C
 * @param speed  the landing speed (On Tour speed)
 */
void cRider::flagEventLand(bool isPipe, int rsm, int pressMode, const tIntersectInfo* evt, float speed)
{
    cRiderMetrix* metrix = mMetrix;
    int prevNumUber = metrix->Totals.NumUberTricks;
    int prevNumCombo = metrix->Totals.NumComboChainLinks;
    int prevPoints = metrix->Totals.TotalPoints;
    float powerUp = metrix->evLand(IsRidingFakie != IsGoofyStance, isPipe, rsm, pressMode);
    cRiderMetrix* metrixAfter = mMetrix;
    int curNumUber = metrixAfter->Totals.NumUberTricks;
    int curNumCombo = metrixAfter->Totals.NumComboChainLinks;
    int curPoints = metrixAfter->Totals.TotalPoints;
    SSXApp->Game->Replay->eventLand(mAIIndex, metrixAfter->Totals);
    if (prevNumUber < curNumUber)
    {
        int uberLevel = mUberLevel;
        if (uberLevel < eUS_SuperUberMax)
        {
            int numUber = curNumUber - prevNumUber;
            int lim = eUS_SuperUberMax - uberLevel;
            int nv = uberLevel + (numUber < lim ? numUber : lim);
            mUberLevel = nv;
            if (nv == eUS_SuperUberMax)
                mUberTimer = 60.0f;
        }
    }
    mRiderHandler->recordSprayBurst(evt, &evt->Inorm, evt->Stype, speed);
    if (isHuman())
    {
        if (prevNumCombo < curNumCombo)
            this->flagEventReaction(kREACT_EarnComboPos, 0.0f);
        else if (prevNumUber < curNumUber)
            this->flagEventReaction(kREACT_UberPos, 0.0f);
        else if (((cBEStatInterface*)cBE::getBE()->getInterface(3))->shouldCelebrateTrick(mAIIndex,
                curPoints - prevPoints))
            this->flagEventReaction(kREACT_Pos, 0.0f);
    }
    cRider_flagEventBoostPowerUp_fi(((char*)this), powerUp, 1);
    if (0.0f < powerUp)
        mPowerUpTrickTimer = 0.0f;
    vibrationBump(speed * 0.5f);
    gSSXAudio->Land(this, powerUp);
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", cRider_flagEventWipeout);
#ifdef SKIP_ASM
void cRider_verifyRailslideModeDEBUG_view(cRider* self) __asm__("verifyRailslideModeDEBUG__6cRider");
struct sCfg_EB30 { int a; int b; };
extern sCfg_EB30 kAnimIDInvalid_ai;

struct sQuat_EB30
{
    float x, y, z, w;
    sQuat_EB30() {}
    sQuat_EB30(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

extern sQuat_EB30 t4vect_Origin_EB30 __asm__("t4vect_Origin");
extern sQuat_EB30 t4vect_ZAxis_EB30 __asm__("t4vect_ZAxis");

static inline sQuat_EB30 AxisAngle_EB30(const sQuat_EB30& axis, float angle)
{
    float s, c;
    fSinCos(angle * 0.5f, s, c);
    return sQuat_EB30(s * axis.x, s * axis.y, s * axis.z, c);
}

static inline t4Vector GetUp_EB30(cRider* rider) { return rider->mMatrix.row[2]; }

// Clears the anim's position offset and sets its heading quaternion to -angle about t4vect_ZAxis.
static inline void ResetAnimOrientation_EB30(char* vra, float angle)
{
    cRiderAnim* ra = (cRiderAnim*)vra;
    *(sQuat_EB30*)&ra->OrientationOffset.P = t4vect_Origin_EB30;
    ra->OrientationOffset.Q.setAxisAngle(t4vect_ZAxis, -angle);
}


struct sXf_EB30
{
    sQuat_EB30 pos;
    sQuat_EB30 rot;
};

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sQuat_EB30 QuatMul_EB30(const sQuat_EB30& a, const sQuat_EB30& b)
{
#if EE_INLINE_ASM
    sQuat_EB30 r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sQuat_EB30 r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sQuat_EB30 Sub_EB30(const sQuat_EB30& a, const sQuat_EB30& b)
{
#if EE_INLINE_ASM
    sQuat_EB30 r;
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
    sQuat_EB30 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sQuat_EB30 Add_EB30(const sQuat_EB30& a, const sQuat_EB30& b)
{
#if EE_INLINE_ASM
    sQuat_EB30 r;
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
    sQuat_EB30 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline sQuat_EB30 Rot_EB30(const sQuat_EB30& q, const sQuat_EB30& v)
{
#if EE_INLINE_ASM
    sQuat_EB30 r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(v)
        : "memory");
    return r;
#else
    sQuat_EB30 r;
    float diff = q.y * v.z - v.y * q.z;
    float prod = diff * q.w;
    float diff1 = q.x * v.y - v.x * q.y;
    float diff2 = q.z * v.x - v.z * q.x;
    float diff3 = q.y * diff1 - diff2 * q.z;
    float prod1 = diff2 * q.w;
    float diff4 = q.z * diff - diff1 * q.x;
    float prod2 = diff1 * q.w;
    float diff5 = q.x * diff2 - diff * q.y;
    r.x = v.x + prod + prod + diff3 + diff3;
    r.y = v.y + prod1 + prod1 + diff4 + diff4;
    r.z = v.z + prod2 + prod2 + diff5 + diff5;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sQuat_EB30 Scale_EB30(const sQuat_EB30& v, float s)
{
#if EE_INLINE_ASM
    sQuat_EB30 r;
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
    sQuat_EB30 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline sQuat_EB30 Conj_EB30(const sXf_EB30& p)
{
    sQuat_EB30 r;
    r.w = p.rot.w;
    r.x = p.rot.x;
    r.y = p.rot.y;
    r.z = p.rot.z;
    r.x = -r.x;
    r.y = -r.y;
    r.z = -r.z;
    return r;
}

static inline sXf_EB30 Invert_EB30(const sXf_EB30& a)
{
    sXf_EB30 r;
    r.rot = Conj_EB30(a);
    r.pos = Add_EB30(Scale_EB30(Rot_EB30(r.rot, Sub_EB30(a.pos, t4vect_Origin_EB30)), -1.0f), t4vect_Origin_EB30);
    return r;
}

static inline sXf_EB30 Combine_EB30(const sXf_EB30& a, const sXf_EB30& b)
{
    sXf_EB30 r;
    r.rot = QuatMul_EB30(a.rot, b.rot);
    r.pos = Add_EB30(Rot_EB30(a.rot, Sub_EB30(b.pos, t4vect_Origin_EB30)), a.pos);
    return r;
}


/**
 * Puts the rider into a wipeout: rumble, scoring, sounds, impact effect, then the wipeout animation and states.
 *
 * Rumbles (cBeing vtable slot 17, vibrationBump) with the hit strength (+0x30 of @p evt) * 5, takes the boost from
 * cRiderMetrix::evWipeout (On Tour cRiderMetrix::evWipeout(@p isPunch)) and passes it to
 * cRider::flagEventBoostPowerUp(1), plays the hit (cSSXAudio::WipeoutHit), a grunt and the wipeout sound
 * (cSSXAudio::Wipeout), and spawns the impact effect (cRiderHandler::recordSprayBurst) with surface @p surf. CS_Void is set first; a rider
 * sliding sideways on a rail (RailslideMode kRSM_FS or kRSM_BS) is turned +/-90 degrees about its up axis and its anim
 * heading offset follows.
 *
 * It then clears RailslideMode, channels 0, 2 and 8 and PressMode, poses the first frame of @p anim
 * (cRiderAnimBase_getAIAnimFrame, cAnimModel::getFrameRoot), moves the rider so that pose's hip bone (mBoneHips)
 * stays where it
 * is, stores the inverse as the anim orientation offset, plays @p anim and sets CS_Wipeout and MS_Wipeout.
 *
 * @param anim  the wipeout animation (On Tour tAIAnimID wipeoutAnim)
 * @param isPunch  On Tour isPunch: the wipeout came from a punch
 * @param surf  the surface hit (On Tour eSurfaceType surf), for the impact effect
 * @param evt  the collision (On Tour tCollideInfo): contact point/normal at +0x0/+0x20, strength at +0x30
 */
void cRider::flagEventWipeout(int anim, bool isPunch, int surf, const tCollideInfo* evt)
{
    vibrationBump(evt->Vel * 5.0f);
    float amt = mMetrix->evWipeout(isPunch);
    flagEventBoostPowerUp(1, amt);
    cAudioInterface::bxAudio()->WipeoutHit(this);
    cAudioInterface::bxAudio()->PlayGrunt(this, keCharGruntLength_Short, false);
    cAudioInterface::bxAudio()->Wipeout(this, amt);
    mRiderHandler->recordSprayBurst(evt, &evt->Reflect, surf, evt->Vel);
    setControlState(CS_Void);
    if (RailslideMode == kRSM_FS) {
        float ang = 1.5707964f;
        rotateOrientation(GetUp_EB30(this), ang);
        mRiderAnim->changeHeadingOffset(ang);
        ResetAnimOrientation_EB30((char*)mRiderAnim, 0.0f);
    } else if (RailslideMode == kRSM_BS) {
        float ang = -1.5707964f;
        rotateOrientation(GetUp_EB30(this), ang);
        mRiderAnim->changeHeadingOffset(ang);
        ResetAnimOrientation_EB30((char*)mRiderAnim, 0.0f);
    }
    RailslideMode = kRSM_None;
    cRider_verifyRailslideModeDEBUG_view(this);
    doLeanPoseAdjust(getOrientation());
    updateOrientationImplicit();
    mSlewed[0].target = 0.0f;
    mSlewed[0].cur = 0.0f;
    mSlewed[0].rate = 0.0f;
    mSlewed[2].target = 0.0f;
    mSlewed[2].cur = 0.0f;
    mSlewed[2].rate = 0.0f;
    mSlewed[8].target = 0.0f;
    mSlewed[8].cur = 0.0f;
    mSlewed[8].rate = 0.0f;
    PressMode = kPM_None;
    tAnimBlendFrame frame = mRiderAnim->getAIAnimFrame(anim, mSlewed[0].target, kAnimIDInvalid_ai.a);
    tPose animPose = mAnimModel->getFrameRoot(frame, 0);
    cAnimModel* trk = mAnimModel;
    sQuat_EB30* n = (sQuat_EB30*)((mBoneHips << 4) + (int)trk->BoneOffset);
    sXf_EB30 node;
    node.pos = sQuat_EB30(n->x * trk->ScaleVect.x, n->y * trk->ScaleVect.y,
                          n->z * trk->ScaleVect.z, n->w * trk->ScaleVect.w);
    node.rot = *(sQuat_EB30*)((char*)mAnimModel->BoneQuaternion + (mBoneHips << 4));
    sXf_EB30 y = Combine_EB30(node, Invert_EB30((const sXf_EB30&)animPose));
    *(sXf_EB30*)&mPosition = Combine_EB30(*(sXf_EB30*)&mPosition, y);
    updateOrientationImplicit();
    sXf_EB30 w = Invert_EB30(y);
    mRiderAnim->changeOrientationOffset(*(tPose*)&w);
    mRiderAnim->play(anim, false, -1.0f);
    setControlState(CS_Wipeout);
    setMotionState(MS_Wipeout);
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventWorld__6cRiderif);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Handles a world (script) event on the rider.
 *
 * @p kind 1-3 pass @p amt to flagEventSpeedBoost, flagEventTrickBoost and flagEventTrickMultiplier; 4 adds @p amt to
 * the boost meter (cRider::flagEventBoostPowerUp, source mask 8); 5 forces an automatic reset of kind 4
 * (cRider_checkForReset with 0, 4); 6 adds (int) @p amt points (cRider::flagEventAddPoints); 0 and 7 do nothing.
 * Called by AIEventFunc with a rider from the AI's list.
 *
 * @param kind  the event id
 * @param amt  the event's value
 */
void cRider::flagEventWorld(int kind, float amt)
{
    switch (kind) {
    case 0:
        break;
    case 1:
        flagEventSpeedBoost(amt);
        break;
    case 2:
        flagEventTrickBoost(amt);
        break;
    case 3:
        flagEventTrickMultiplier(amt);
        break;
    case 4:
        flagEventBoostPowerUp(8, amt);
        break;
    case 6:
        flagEventAddPoints((int)amt);
        break;
    case 5:
        checkForReset(0, eAR_Scripted);
        break;
    case 7:
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/riderevent", flagEventWipeoutRecover__6cRiderb);
#ifdef SKIP_ASM
/**
 * Tells the rider metrix the rider got up after a wipeout and adds the boost it returns.
 *
 * Calls cRider::flagEventBoostPowerUp with source mask 1 and cRiderMetrix::evWipeoutRecover's result for the rider's
 * mMetrix.
 *
 * @param isUserRecover  whether the player recovered by hand (passed on to the metrix)
 */
void cRider::flagEventWipeoutRecover(bool isUserRecover)
{
    flagEventBoostPowerUp(1, mMetrix->evWipeoutRecover(isUserRecover));
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventMissionStart__6cRider);
#ifdef SKIP_ASM
/**
 * Tells the rider metrix a mission started: returns cRiderMetrix::evMissionStart on the rider's mMetrix.
 *
 * @return cRiderMetrix::evMissionStart's result (0.0)
 */
float cRider::flagEventMissionStart()
{
    return mMetrix->evMissionStart();
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventMissionSuccess__6cRiderii);
#ifdef SKIP_ASM
/**
 * Rewards the rider for passing a mission: shows and adds the cash, and records the challenge award.
 *
 * Calls cRiderMetrix::evMissionSuccess (On Tour cRiderMetrix::evMissionSuccess) on the metrix (+0x790) with @p money, then cBERewardInterface_awardUserBigChallenge (On
 * Tour cBERewardInterface::awardUserBigChallenge) on BE interface 0xD with mAIIndex and @p peakID. On Tour adds a third
 * argument (ML) that retail does not have.
 *
 * @param peakID  the peak the mission belongs to (On Tour peakID)
 * @param money  the cash reward (On Tour money)
 */
void cRider::flagEventMissionSuccess(int peakID, int money)
{
    mMetrix->evMissionSuccess(money);
    ((cBERewardInterface*)cBE::getBE()->getInterface(13))->awardUserBigChallenge(mAIIndex, peakID);
}
#endif

//100%
INCLUDE_ASM("ai/riderevent", flagEventAddCollectible__6cRiderii);
#ifdef SKIP_ASM
/**
 * Credits the rider with a collected peak collectible: a cash event and the BE collectible reward check.
 *
 * Calls cRiderMetrix::evAddCash(kRMCS_Collectible, money) on mMetrix and cBERewardInterface_awardUserCollectible()
 * for the rider's mAIIndex.
 *
 * @param peakID  the peak whose collectible was taken (On Tour peakID)
 * @param money  the collectible's cash (On Tour money)
 */
void cRider::flagEventAddCollectible(int peakID, int money)
{
    if (PC_HOOK_HANDLED(freeroam_collectible, this)) // PC: no collectibles in a multi-rider free ride (pc/net)
        return;
    mMetrix->evAddCash(kRMCS_Collectible, money);
    ((cBERewardInterface*)cBE::getBE()->getInterface(13))->awardUserCollectible(mAIIndex, peakID);
}
#endif
