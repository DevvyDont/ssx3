#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "ai/riderhandler.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "intersect/bxnash.h"
#include "animation/rideranimbase.h"
#include "world/instancerecord.h"
#include "animation/animsequencer.h"
#include "animation/gameanimmap.h"
#include "fe/ferider.h"
#include "animation/animmodel.h"
#include "ai/focusbox.h"
#include "ai/dangerman.h"
#include "ai/rideranim.h"
#include "camera/trigger/cameratriggerman.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/controlcmd.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#include "replay/bxreplayframe.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "main/game.h"
#include "ai/ai.h"
#include "intersect/riderspheretree.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "path/aipath.h"
#include "replay/frameptr.h"

struct cReplayFramePtr;

//100%
INCLUDE_ASM("ai/rideranim", readFromReplayFrame__9cFocusManP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the focus manager's state from a replay frame.
 *
 * Reads back what cFocusMan::writeToReplayFrame stored: LastUpdateTick, the LastUpdatePos of each registered box
 * record, NumFocusInstances and the instance records (the frame's readReplayInstance). It sets IsEven to 1
 * and marks every restored record as in focus: m_iFlags gets 0x100 set and 0x200 cleared. Called by
 * cReplay::restoreFrame.
 *
 * @param data  the replay frame (cReplayFramePtr) read from
 */
void cFocusMan::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)&LastUpdateTick, 4);
    for (int i = 0; i < NumBoxes; i++)
        data->read((char*)&Boxes[i].LastUpdatePos, 0x10);
    IsEven = 1;
    data->read((char*)&NumFocusInstances, 4);
    for (int j = 0; j < NumFocusInstances; j++) {
        tInstanceRecord* it = data->readReplayInstance();
        it->m_iFlags = (it->m_iFlags | 0x100) & 0xFFFFFDFF;
        FocusInstances[j] = it;
    }
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", updateRule__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" tAIAnimPlayAttr* cAIAnimEventMap_getAnimPlayAttr(int id);
// PORT: the handlers are defined later in the unit with mixed parameter/return types; bind uniform views by asm label
extern "C" int f_001045D8_36A0(void* self, void* x, void* anim, float dt) __asm__("onUpdateASYNC_GATEROCK__10cRiderAnimP14cAnimSequencerP13cAnimSequencef");
extern "C" int f_001045B8_36A0(void* self, void* x, void* anim, float dt) __asm__("cRiderAnim_onUpdateASYNC_AIR_CYC");

/**
 * Runs the per-frame update rule of the animation playing in one of the rider's sequencers.
 *
 * Looks up the animation's play attributes (cAIAnimEventMap_getAnimPlayAttr(*anim): a 0x1C-byte record of
 * cAIAnimEventMap_AnimPlayAttr; On Tour calls this lookup getAnimPlayAttr) and dispatches on its update rule (+0x4, a
 * tAIAnimUpdateRuleID) to one of 16 handlers, cRiderAnim::onUpdateFWD .. cRiderAnim_onUpdateASYNC_BP_BAL (On Tour
 * onUpdateFWD .. onUpdateASYNC_BP_BAL). When the handler returns 0 and Rider (+0x60) is a human (mIsHuman) local
 * (mIsLocal) rider, it then runs cRiderAnim::checkForSoundEvents (On Tour checkForSoundEvents). Virtual: slot 2 of
 * cRiderAnim_vtbl.
 *
 * @param x  the animation sequencer (cAnimSequencer) being updated
 * @param anim  the sequence (cAnimSequence); its first word is the tAIAnimID
 * @param dt  the time step in seconds
 */
void cRiderAnim::updateRule(cAnimSequencer* x, cAnimSequence* anim, float dt)
{
    int done = 0;
    switch (cAIAnimEventMap_getAnimPlayAttr(anim->SequenceID)->UpdateRule) {
    case kAAU_FWD:
        done = onUpdateFWD(x, anim, dt);
        break;
    case kAAU_HOLD_LAST:
        done = onUpdateHOLD_LAST(x, anim, dt);
        break;
    case kAAU_CYCLE:
        done = onUpdateCYCLE(x, anim, dt);
        break;
    case kAAU_ASYNC_CRUISE3:
        done = onUpdateASYNC_CRUISE3(x, (int*)anim, dt);
        break;
    case kAAU_ASYNC_CRUISE5:
        done = onUpdateASYNC_CRUISE5(x, (int*)anim, dt);
        break;
    case kAAU_ASYNC_RAIL:
        done = onUpdateASYNC_RAIL(x, anim, dt);
        break;
    case kAAU_ASYNC_BRAKE:
        done = onUpdateASYNC_BRAKE(x, anim, dt);
        break;
    case kAAU_ASYNC_PREWIND:
        done = onUpdateASYNC_PREWIND(x, anim, dt);
        break;
    case kAAU_ASYNC_GATEROCK:
        done = f_001045D8_36A0(((char*)this), x, anim, dt);
        break;
    case kAAU_ASYNC_HANDPLANT:
        done = onUpdateASYNC_HANDPLANT(x, (int*)anim, dt);
        break;
    case kAAU_ASYNC_UBERGRIND:
        done = onUpdateASYNC_UBERGRIND(x, (int*)anim, dt);
        break;
    case kAAU_ASYNC_AIR_ADJ:
        done = onUpdateASYNC_AIR_ADJ(x, anim, dt);
        break;
    case kAAU_ASYNC_AIR_CYC:
        done = f_001045B8_36A0(((char*)this), x, anim, dt);
        break;
    case kAAU_ASYNC_BP_PIVOT:
        done = onUpdateASYNC_BP_PIVOT(x, anim, dt);
        break;
    case kAAU_ASYNC_BP_INTO:
        done = onUpdateASYNC_BP_INTO(x, anim, dt);
        break;
    case kAAU_ASYNC_BP_BAL:
        done = onUpdateASYNC_BP_BAL(x, (int*)anim, dt);
        break;
    }
    if (done == 0) {
        cRider* rider = Rider;
        if (((char*)rider) != 0) {
            int ok = 0;
            if (rider->mIsHuman != 0) {
                ok = rider->mIsLocal != 0;
            }
            if (ok) {
                checkForSoundEvents(anim);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", expireRule__10cRiderAnimP14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int cRiderAnim_onExpireNOP_3918(void* self, void* ev, void* data) __asm__("cRiderAnim_onExpireNOP");
extern "C" int cRiderAnim_onExpireBLENDTO_AIR_3918(void* self, void* ev, void* data) __asm__("cRiderAnim_onExpireBLENDTO_AIR");
extern "C" int cRiderAnim_onExpireINTO_PRESS_3918(void* self, void* ev, void* data) __asm__("cRiderAnim_onExpireINTO_PRESS");



/**
 * Runs the expire rule of the animation that finished in a sequencer and records the animation to play next.
 *
 * The sequencer index is @p ev's position in the 8-byte sequencer array at +0x50. It looks up the play attributes of
 * the sequence's animation (cAIAnimEventMap_getAnimPlayAttr(*data); On Tour getAnimPlayAttr) and dispatches on the
 * expire rule (+0x8, a tAIAnimExpireRuleID) to one of 11 handlers, cRiderAnim_onExpireNOP ..
 * cRiderAnim::onExpireBLENDTO_GEAR_CYC (On Tour onExpireNOP, onExpireINTO_AIR, ...; On Tour adds SK_ skier variants).
 * The handler's result, the next tAIAnimID, goes into the word at +index*4; a rule outside 0..10 stores nothing.
 * Virtual: slot 3 of cRiderAnim_vtbl.
 *
 * @param ev  the sequencer whose animation expired (an element of the array at +0x50)
 * @param data  the expiring sequence; its first word is the tAIAnimID
 */
// Runs the handler for an animation event's type and stores its result in the per-event slot.
void cRiderAnim::expireRule(cAnimSequencer* ev, cAnimSequence* data)
{
    int idx = ev - Sequencer;
    tAIAnimPlayAttr* info = cAIAnimEventMap_getAnimPlayAttr(data->SequenceID);
    switch (info->ExpireRule) {
    case kAAE_NOP:
        CurrentAnimID[idx] = cRiderAnim_onExpireNOP_3918((this), ev, data);
        break;
    case kAAE_INTO_AIR:
        CurrentAnimID[idx] = onExpireINTO_AIR(ev, data);
        break;
    case kAAE_INTO_SPIN_CYC:
        CurrentAnimID[idx] = onExpireINTO_SPIN_CYC(ev, (int*)data);
        break;
    case kAAE_INTO_CRUISE:
        CurrentAnimID[idx] = onExpireINTO_CRUISE(ev, data);
        break;
    case kAAE_BLENDTO_CRUISE:
        CurrentAnimID[idx] = onExpireBLENDTO_CRUISE(ev, data);
        break;
    case kAAE_BLENDTO_AIR:
        CurrentAnimID[idx] = cRiderAnim_onExpireBLENDTO_AIR_3918((this), ev, data);
        break;
    case kAAE_BLENDTO_RAIL:
        CurrentAnimID[idx] = onExpireBLENDTO_RAIL(ev, data);
        break;
    case kAAE_INTO_FL_STAND:
        CurrentAnimID[idx] = onExpireINTO_FL_STAND(ev, data);
        break;
    case kAAE_INTO_RSFS:
        CurrentAnimID[idx] = onExpireINTO_RSFS(ev, data);
        break;
    case kAAE_INTO_PRESS:
        CurrentAnimID[idx] = cRiderAnim_onExpireINTO_PRESS_3918((this), ev, data);
        break;
    case kAAE_BLENDTO_GEAR_CYC:
        CurrentAnimID[idx] = onExpireBLENDTO_GEAR_CYC(ev, data);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", checkForSoundEvents__10cRiderAnimP13cAnimSequence);
#ifdef SKIP_ASM
struct sEnt_3AA0 {
    char pad[0x10];
    unsigned short first;
    unsigned short count;
};

struct sRec_3AA0 {
    unsigned short a;
    unsigned short b;
};

struct sBank_3AA0 {
    int pad[2];
    sEnt_3AA0* ents;
    int padC;
    sRec_3AA0* recs;
};


struct sBankTab_3AA0 {
    sBank_3AA0* banks[1];
};

extern sBankTab_3AA0* cAnimDataBase_TheAnimDataBase;
extern "C" void triggerAnimSound__10cRiderAnimUs(cRiderAnim*, unsigned short);

/**
 * Plays the sounds tagged on the frames a rider animation just passed.
 *
 * The tag count and tag words come from cAnimDataBase_TheAnimDataBase (bank = id & 0xFF, entry = id >> 8 of the
 * sequence's animation id at +4). For each tag whose event the sequence's +0xB0 object reports through tEventFlags::isSet1
 * and tEventFlags::isJustChanged, and whose tag word has bit 15 set, it clears the event (tEventFlags::clear1) and plays the sound
 * (cRiderAnim::triggerAnimSound with the low 15 bits). cRiderAnim::updateRule calls it for local human riders.
 *
 * @param sequence  the animation sequence
 */
void cRiderAnim::checkForSoundEvents(cAnimSequence* sequence)
{
    int n = cAnimDataBase_TheAnimDataBase->banks[sequence->SubAnims[0].AnimID & 0xFF]->ents[sequence->SubAnims[0].AnimID >> 8].count;
    for (int i = 0; i < n; i++) {
        int ok = 0;
        if (sequence->Events.isSet1(i) && sequence->Events.isJustChanged(i))
            ok = 1;
        if (ok) {
            sBank_3AA0* animBank = cAnimDataBase_TheAnimDataBase->banks[sequence->SubAnims[0].AnimID & 0xFF];
            unsigned short soundEvent = animBank->recs[animBank->ents[sequence->SubAnims[0].AnimID >> 8].first + i].b;
            if (soundEvent & 0x8000) {
                sequence->Events.clear1(i);
                triggerAnimSound(soundEvent & 0x7FFF);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_updatePosNegSlider);
#ifdef SKIP_ASM
// The rider-anim helpers below read the map as *(GameAnimMap + gad): the subscript GameAnimMap[gad] swaps the addu
// operands against retail.
/**
 * Shows one of two animations at the point a signed weight selects, then advances the sequence's blend.
 *
 * For a negative @p weight sub-animation 0 becomes @p negAnim, otherwise @p posAnim (each mapped through GameAnimMap of
 * cGameAnimMap::TheGameAnimMap), at |weight| times its length (SubAnims[0].TotalTime). Then the blend weight
 * advances by @p dt / 60 (cAnimSequence::updateWeight); when that reports the end, the sequence is expired
 * (cAnimSequencer::expire).
 *
 * @param x  the sequencer
 * @param anim  the sequence
 * @param posAnim  the game animation for positive weights
 * @param negAnim  the game animation for negative weights
 * @param dt  the time step, multiplied by 1/60
 * @param weight  the slider position, -1 to 1
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::updatePosNegSlider(void* x, cAnimSequence* anim, int posAnim, int negAnim, float dt, float weight)
{
    if (weight < 0.0f) {
        anim->setSubAnim(0, *(cGameAnimMap::TheGameAnimMap->GameAnimMap + negAnim));
        anim->setSubAnimTime(0, -weight * anim->SubAnims[0].TotalTime);
    } else {
        anim->setSubAnim(0, *(cGameAnimMap::TheGameAnimMap->GameAnimMap + posAnim));
        anim->setSubAnimTime(0, weight * anim->SubAnims[0].TotalTime);
    }
    if (anim->updateWeight(dt * (1.0f / 60.0f)) != 0) {
        ((cAnimSequencer*)x)->expire(anim);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_update3Cycle);
#ifdef SKIP_ASM
/**
 * Blends a centre animation cycle with its negative or positive variant by a signed weight.
 *
 * Sub-animation 0 becomes @p cenAnim; sub-animation 1 becomes @p posAnim when @p w is positive, otherwise @p negAnim
 * (and w is negated); the weights are 1 - w and w (ids mapped through GameAnimMap of
 * cGameAnimMap::TheGameAnimMap). Sub-animation 0 loops (type 1) and advances by @p dt / 60; sub-animation 1 follows at
 * the same fraction of its own length (SubAnims[1].TotalTime). Then the blend weight advances, expiring the sequence
 * at its end.
 *
 * @param x  the sequencer
 * @param anim  the sequence
 * @param negAnim  the game animation for negative weights
 * @param cenAnim  the centre game animation
 * @param dt  the time step, multiplied by 1/60
 * @param w  the weight, -1 to 1
 * @param posAnim  the game animation for positive weights
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::update3Cycle(void* x, cAnimSequence* anim, int negAnim, int cenAnim, float dt, float w, int posAnim)
{
    anim->setSubAnim(0, *(cGameAnimMap::TheGameAnimMap->GameAnimMap + cenAnim));
    if (0.0f < w) {
        anim->setSubAnim(1, *(cGameAnimMap::TheGameAnimMap->GameAnimMap + posAnim));
    } else {
        w = -w;
        anim->setSubAnim(1, *(cGameAnimMap::TheGameAnimMap->GameAnimMap + negAnim));
    }
    anim->setSubAnimWeight(0, 1.0f - w);
    anim->setSubAnimWeight(1, w);
    anim->setSubAnimType(0, 1);
    float stepTime = dt * (1.0f / 60.0f);
    anim->updateSubAnim(0, stepTime);
    anim->setSubAnimTime(1, anim->SubAnims[0].Time / anim->SubAnims[0].TotalTime * anim->SubAnims[1].TotalTime);
    if (anim->updateWeight(stepTime)) {
        ((cAnimSequencer*)x)->expire(anim);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_update5Cycle);
#ifdef SKIP_ASM
/**
 * Blends two neighbouring animation cycles out of five, chosen by a signed weight.
 *
 * Above 0.5 it blends @p posEndAnim with @p posMidAnim (w = (weight - 0.5) * 2), above 0 @p posMidAnim with @p cenAnim
 * (w = 2 * weight), above -0.5 @p cenAnim with @p negMidAnim (w = 2 * weight + 1), otherwise @p negMidAnim with
 * @p negEndAnim (w = (weight + 1) * 2). The first goes to sub-animation 0 (replaced only when it changes, keeping its
 * time fraction), the second to sub-animation 1; the weights are w and 1 - w. Sub-animation 0 loops and advances by
 * @p dt / 60, sub-animation 1 follows at the same fraction of its length, then the blend weight advances, expiring the
 * sequence at its end.
 *
 * @param x  the sequencer
 * @param anim  the sequence
 * @param negEndAnim  the game animation at weight -1
 * @param negMidAnim  the game animation at weight -0.5
 * @param cenAnim  the game animation at weight 0
 * @param posMidAnim  the game animation at weight 0.5
 * @param posEndAnim  the game animation at weight 1
 * @param dt  the time step, multiplied by 1/60
 * @param weight  the weight, -1 to 1
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::update5Cycle(cAnimSequencer* x, cAnimSequence* anim, float dt, int negEndAnim, int negMidAnim,
                              int cenAnim, int posMidAnim, int posEndAnim, float weight)
{
    int from, to;
    float w;
    if (weight > 0.5f) {
        from = posEndAnim;
        to = posMidAnim;
        w = (weight - 0.5f) * 2.0f;
    } else if (weight > 0.0f) {
        from = posMidAnim;
        to = cenAnim;
        w = weight * 2.0f;
    } else if (weight > -0.5f) {
        from = cenAnim;
        to = negMidAnim;
        w = weight * 2.0f + 1.0f;
    } else {
        from = negMidAnim;
        to = negEndAnim;
        w = (weight + 1.0f) * 2.0f;
    }
    if (*(cGameAnimMap::TheGameAnimMap->GameAnimMap + from) != anim->SubAnims[0].AnimID) {
        float frameFraction = anim->SubAnims[0].Time / anim->SubAnims[0].TotalTime;
        anim->setSubAnim(0, *(cGameAnimMap::TheGameAnimMap->GameAnimMap + from));
        anim->setSubAnimTime(0, anim->SubAnims[0].TotalTime * frameFraction);
    }
    anim->setSubAnim(1, *(cGameAnimMap::TheGameAnimMap->GameAnimMap + to));
    anim->setSubAnimWeight(0, w);
    anim->setSubAnimWeight(1, 1.0f - w);
    anim->setSubAnimType(0, 1);
    float stepTime = dt * (1.0f / 60.0f);
    anim->updateSubAnim(0, stepTime);
    anim->setSubAnimTime(1, anim->SubAnims[0].Time / anim->SubAnims[0].TotalTime * anim->SubAnims[1].TotalTime);
    if (anim->updateWeight(stepTime)) {
        x->expire(anim);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_updateIntoCycle);
#ifdef SKIP_ASM
/**
 * Plays an animation once and then switches the sequence to a looping one.
 *
 * While sub-animation 0 is @p intoAnim (mapped through GameAnimMap of cGameAnimMap::TheGameAnimMap) it plays
 * once (type 0) by @p dt / 60, and once its time reaches its length it becomes @p cycleAnim, looping (type 1) from time
 * 0. Otherwise sub-animation 0 just advances. Then the blend weight advances, expiring the sequence at its end.
 *
 * @param x  the sequencer
 * @param anim  the sequence
 * @param intoAnim  the game animation played first
 * @param dt  the time step, multiplied by 1/60
 * @param cycleAnim  the looping game animation that follows
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::updateIntoCycle(cAnimSequencer* x, cAnimSequence* anim, float dt, int intoAnim, int cycleAnim)
{
    if (anim->SubAnims[0].AnimID == *(cGameAnimMap::TheGameAnimMap->GameAnimMap + intoAnim)) {
        anim->setSubAnimType(0, 0);
        anim->updateSubAnim(0, dt * (1.0f / 60.0f));
        if (anim->SubAnims[0].Time >= anim->SubAnims[0].TotalTime) {
            anim->setSubAnim(0, *(cGameAnimMap::TheGameAnimMap->GameAnimMap + cycleAnim));
            anim->setSubAnimType(0, 1);
            anim->setSubAnimTime(0, 0.0f);
        }
    } else {
        anim->updateSubAnim(0, dt * (1.0f / 60.0f));
    }
    if (anim->updateWeight(dt * (1.0f / 60.0f))) {
        x->expire(anim);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_onUpdateASYNC_CRUISE3);
#ifdef SKIP_ASM
/**
 * Update rule 3 of cRiderAnim::updateRule: a three-way cruise blend.
 *
 * The weight is the rider's (+0x60) +0x1FC, negated when the rider's +0x320 is set. Sequence kAID_CruiseCrouchSlow (7)
 * blends game animations 17 / 15 / 16, kAID_CruiseAirCrouch (10) 26 / 23 / 25, any other 26 / 24 / 25 (negative /
 * centre / positive) with cRiderAnim_update3Cycle.
 *
 * @param sequencer  the sequencer
 * @param sequence  the sequence (first word: its animation id)
 * @param deltaTime  the time step
 * @return cRiderAnim_update3Cycle's result: 1 when the sequence was expired
 */
int cRiderAnim::onUpdateASYNC_CRUISE3(cAnimSequencer* sequencer, int *sequence, float deltaTime)
{
    float var_f13;
    cRider* temp_3;

    temp_3 = Rider;
    var_f13 = temp_3->mSlewed[1].cur;
    if (temp_3->IsRidingFakie != 0) {
        var_f13 = -var_f13;
    }
    if (*sequence == kAID_CruiseCrouchSlow) {
        return update3Cycle(sequencer, (cAnimSequence*)sequence, 17, 0xF, deltaTime, var_f13, 0x10);
    }
    if (*sequence == kAID_CruiseAirCrouch) {
        return update3Cycle(sequencer, (cAnimSequence*)sequence, 26, 23, deltaTime, var_f13, 25);
    }
    return update3Cycle(sequencer, (cAnimSequence*)sequence, 26, 0x18, deltaTime, var_f13, 25);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_onUpdateASYNC_CRUISE5);
#ifdef SKIP_ASM
/**
 * Update rule 4 of cRiderAnim::updateRule: a five-way cruise blend.
 *
 * The weight is the rider's (+0x60) +0x1FC, negated when the rider's +0x320 is set. The sequence picks the five game
 * animations (negative end, negative middle, centre, positive middle, positive end): kAID_CruiseCrouch (6) gives 14 13
 * 10 11 12, kAID_CruiseFast (8) 22 21 18 19 20, kAID_CruiseIce (14) 32 31 27 29 30, kAID_CruiseCrouchIce (15) 32 31 28
 * 29 30, any other 9 8 5 6 7. They go to cRiderAnim_update5Cycle.
 *
 * @param x  the sequencer
 * @param anim  the sequence (first word: its animation id)
 * @param dt  the time step
 * @return cRiderAnim_update5Cycle's result: 1 when the sequence was expired
 */
int cRiderAnim::onUpdateASYNC_CRUISE5(cAnimSequencer* x, int* anim, float dt)
{
    cRider* rider = Rider;
    float weight = rider->mSlewed[1].cur;
    if (rider->IsRidingFakie != 0)
        weight = -weight;
    int negEndAnim, negMidAnim, cenAnim, posMidAnim, posEndAnim;
    int animId = *anim;
    if (animId == kAID_CruiseCrouch) {
        negEndAnim = 0xE; negMidAnim = 13; cenAnim = 10; posMidAnim = 11; posEndAnim = 0xC;
    } else if (animId == kAID_CruiseFast) {
        negEndAnim = 22; negMidAnim = 21; cenAnim = 18; posMidAnim = 19; posEndAnim = 20;
    } else if (animId == kAID_CruiseIce) {
        negEndAnim = 0x20; negMidAnim = 0x1F; cenAnim = 27; posMidAnim = 29; posEndAnim = 0x1E;
    } else if (animId != kAID_CruiseCrouchIce) {
        negEndAnim = 9; negMidAnim = 8; cenAnim = 5; posMidAnim = 6; posEndAnim = 7;
    } else {
        negEndAnim = 0x20; negMidAnim = 0x1F; cenAnim = 0x1C; posMidAnim = 29; posEndAnim = 0x1E;
    }
    return update5Cycle(x, (cAnimSequence*)anim, dt, negEndAnim, negMidAnim, cenAnim,
                                   posMidAnim, posEndAnim, weight);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onUpdateASYNC_RAIL__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
/**
 * Update rule 5 of cRiderAnim::updateRule: a three-way rail blend.
 *
 * The weight is the rider's (+0x60) +0x238, negated when the rider's +0x320 is set. Sequence kAID_RSBalance (18) blends
 * game animations 65 / 63 / 64, kAID_RSFSBalance (19) 68 / 66 / 67, any other 71 / 69 / 70 (negative / centre /
 * positive) with cRiderAnim_update3Cycle.
 *
 * @param sequencer  the sequencer
 * @param sequence  the sequence
 * @param deltaTime  the time step
 * @return cRiderAnim_update3Cycle's result
 */
bool cRiderAnim::onUpdateASYNC_RAIL(cAnimSequencer* sequencer, cAnimSequence* sequence, float deltaTime)
{
    int var_7;
    int var_8;
    int var_9;
    float var_f13;
    cRider* temp_3;

    temp_3 = Rider;
    var_f13 = temp_3->mSlewed[6].cur;
    if (temp_3->IsRidingFakie != 0) {
        var_f13 = -var_f13;
    }
    switch (sequence->SequenceID) {
    case kAID_RSBalance:
        var_7 = 65;
        var_8 = 0x3F;
        var_9 = 0x40;
        break;
    default:
        var_7 = 71;
        var_8 = 69;
        var_9 = 70;
        break;
    case kAID_RSFSBalance:
        var_7 = 68;
        var_8 = 66;
        var_9 = 67;
        break;
    }
    return update3Cycle(sequencer, sequence, var_7, var_8, deltaTime, var_f13, var_9);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onUpdateASYNC_BRAKE__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
/**
 * Update rule 6 of cRiderAnim::updateRule: a three-way brake blend.
 *
 * The weight is the rider's (+0x60) +0x214, negated when the rider's +0x320 is 0 (the other rules negate when it is
 * set). It blends game animations 36 / 33 / 34 (negative / centre / positive) with cRiderAnim_update3Cycle.
 *
 * @param sequencer  the sequencer
 * @param sequence  the sequence
 * @param dt  the time step
 * @return cRiderAnim_update3Cycle's result
 */
bool cRiderAnim::onUpdateASYNC_BRAKE(cAnimSequencer* sequencer, cAnimSequence* sequence, float dt)
{
    float var_f13;
    cRider* temp_3;

    temp_3 = Rider;
    var_f13 = temp_3->mSlewed[3].cur;
    if (temp_3->IsRidingFakie == 0) {
        var_f13 = -var_f13;
    }
    return update3Cycle(sequencer, sequence, 36, 33, dt, var_f13, 34);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_onUpdateASYNC_UBERGRIND);
#ifdef SKIP_ASM
/**
 * Update rule 10 of cRiderAnim::updateRule: a positive / negative slider.
 *
 * Sequence kAID_RSFSGrind1Bal (218) uses game animations 362 / 363, kAID_RSFSGrind2Bal (226) 371 / 372,
 * kAID_RSFSGrind3Bal (234) 380 / 381, any other 389 / 390 (positive / negative), with the rider's (+0x60) +0x238 as the
 * weight, through cRiderAnim_updatePosNegSlider.
 *
 * @param sequencer  the sequencer
 * @param sequence  the sequence (first word: its animation id)
 * @param deltaTime  the time step
 * @return cRiderAnim_updatePosNegSlider's result: 1 when the sequence was expired
 */
int cRiderAnim::onUpdateASYNC_UBERGRIND(cAnimSequencer* sequencer, int *sequence, float deltaTime)
{
    int x = *sequence;
    if (x == kAID_RSFSGrind1Bal) {
        return updatePosNegSlider(sequencer, (cAnimSequence*)sequence, 362, 363, deltaTime, Rider->mSlewed[6].cur);
    }
    if (x == kAID_RSFSGrind2Bal) {
        return updatePosNegSlider(sequencer, (cAnimSequence*)sequence, 371, 372, deltaTime, Rider->mSlewed[6].cur);
    }
    if (x == kAID_RSFSGrind3Bal) {
        return updatePosNegSlider(sequencer, (cAnimSequence*)sequence, 380, 381, deltaTime, Rider->mSlewed[6].cur);
    }
    return updatePosNegSlider(sequencer, (cAnimSequence*)sequence, 389, 390, deltaTime, Rider->mSlewed[6].cur);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onUpdateASYNC_PREWIND__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
/**
 * Update rule 7 of cRiderAnim::updateRule: sets the animation's frame from the rider's prewind amounts.
 *
 * The time of sub-animation 0 is the larger of |rider +0x2A4| and |rider +0x2B0| (rider at +0x60) times the sequence's
 * length. Then the blend weight advances by @p dt / 60, expiring the sequence at its end.
 *
 * @param x  the sequencer
 * @param anim  the sequence
 * @param dt  the time step
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::onUpdateASYNC_PREWIND(cAnimSequencer* x, cAnimSequence* anim, float dt)
{
    cRider* rider = Rider;
    float absSlew15 = AbsF(rider->mSlewed[15].cur);
    float absSlew16 = AbsF(rider->mSlewed[16].cur);
    float framePercent = (absSlew16 < absSlew15) ? absSlew15 : absSlew16;
    anim->setSubAnimTime(0, framePercent * anim->SubAnims[0].TotalTime);
    if (anim->updateWeight(dt * (1.0f / 60.0f)) != 0) {
        x->expire(anim);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onUpdateASYNC_AIR_ADJ__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
static inline float clamp_43F8(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

/**
 * Update rule 11 of cRiderAnim::updateRule: adjusts an air animation by the rider's control amounts.
 *
 * Sequences kAID_IntoAirAdjL .. kAID_IntoAirAdjBwdL (297-304) select a looping sub-animation 1 (game animations
 * 165-172; 165 for others). The amount is the larger of |rider +0x298| and |rider +0x28C| (rider at +0x60), clamped to
 * 0..1: sub-animation 1 gets weight 0.25 + 0.75 * amount and sub-animation 0 the rest, sub-animation 0's time is the
 * amount times the length, and sub-animation 1 advances by @p dt / 60. Then the blend weight advances, expiring the
 * sequence at its end.
 *
 * @param x  the sequencer
 * @param anim  the sequence (first word: its animation id)
 * @param dt  the time step
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::onUpdateASYNC_AIR_ADJ(cAnimSequencer* x, cAnimSequence* anim, float dt)
{
    int slot = 165;
    switch (anim->SequenceID) {
    case kAID_IntoAirAdjL: slot = 165; break;
    case kAID_IntoAirAdjFwdL: slot = 171; break;
    case kAID_IntoAirAdjFwd: slot = 168; break;
    case kAID_IntoAirAdjFwdR: slot = 172; break;
    case kAID_IntoAirAdjR: slot = 166; break;
    case kAID_IntoAirAdjBwdR: slot = 170; break;
    case kAID_IntoAirAdjBwd: slot = 167; break;
    case kAID_IntoAirAdjBwdL: slot = 169; break;
    }
    anim->setSubAnim(1, *(cGameAnimMap::TheGameAnimMap->GameAnimMap + slot));
    anim->setSubAnimType(1, 1);
    cRider* rider = Rider;
    float absSlew14 = AbsF(rider->mSlewed[14].cur);
    float absSlew13 = AbsF(rider->mSlewed[13].cur);
    float framePercent = (absSlew13 < absSlew14) ? absSlew14 : absSlew13;
    framePercent = clamp_43F8(framePercent, 0.0f, 1.0f);
    float w = framePercent * 0.75f + 0.25f;
    anim->setSubAnimWeight(0, 1.0f - w);
    anim->setSubAnimWeight(1, w);
    anim->setSubAnimTime(0, framePercent * anim->SubAnims[0].TotalTime);
    float stepTime = dt * (1.0f / 60.0f);
    anim->updateSubAnim(1, stepTime);
    if (anim->updateWeight(stepTime)) {
        x->expire(anim);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_onUpdateASYNC_AIR_CYC);
#ifdef SKIP_ASM
extern "C" int cRiderAnim_updateIntoCycle_45B8(int, int, int, float, int, int) __asm__("cRiderAnim_updateIntoCycle");

/**
 * Update rule 12 of cRiderAnim::updateRule: plays game animation 137 once, then loops 138 (cRiderAnim_updateIntoCycle).
 *
 * @param riderAnim  the rider animation object
 * @param sequencer  the sequencer
 * @param sequence  the sequence
 * @param dt  the time step
 * @return cRiderAnim_updateIntoCycle's result: 1 when the sequence was expired
 */
extern "C" int cRiderAnim_onUpdateASYNC_AIR_CYC(int riderAnim, int sequencer, int sequence, float dt) {
    return cRiderAnim_updateIntoCycle_45B8(riderAnim, sequencer, sequence, dt, 137, 138);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onUpdateASYNC_GATEROCK__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
/**
 * Update rule 8 of cRiderAnim::updateRule: sets the animation's frame from the rider's gate state.
 *
 * The time of sub-animation 0 is the sequence's length times the float at +0x2A0 of the rider's +0x77C object (rider at
 * +0x60). Then the blend weight advances by @p dt / 60, expiring the sequence at its end.
 *
 * @param x  the sequencer
 * @param anim  the sequence
 * @param dt  the time step
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::onUpdateASYNC_GATEROCK(cAnimSequencer* x, cAnimSequence* anim, float dt)
{
    anim->setSubAnimTime(0, anim->SubAnims[0].TotalTime * Rider->mRiderHandler->GateAnticipate);
    if (anim->updateWeight(dt * (1.0f / 60.0f)) != 0) {
        x->expire(anim);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_onUpdateASYNC_HANDPLANT);
#ifdef SKIP_ASM
/**
 * Update rule 9 of cRiderAnim::updateRule: a positive / negative slider for handplants.
 *
 * Sequence kAID_HPHS_Balance (45) uses game animations 353 / 352, any other 347 / 346 (positive / negative), with the
 * rider's (+0x60) +0x244 as the weight, through cRiderAnim_updatePosNegSlider.
 *
 * @param sequencer  the sequencer
 * @param sequence  the sequence (first word: its animation id)
 * @param deltaTime  the time step
 * @return cRiderAnim_updatePosNegSlider's result: 1 when the sequence was expired
 */
int cRiderAnim::onUpdateASYNC_HANDPLANT(cAnimSequencer* sequencer, int *sequence, float deltaTime)
{
    float w = Rider->mSlewed[7].cur;

    if (*sequence == kAID_HPHS_Balance) {
        return updatePosNegSlider(sequencer, (cAnimSequence*)sequence, 353, 352, deltaTime, w);
    }
    return updatePosNegSlider(sequencer, (cAnimSequence*)sequence, 347, 346, deltaTime, w);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_onUpdateASYNC_BP_BAL);
#ifdef SKIP_ASM
/**
 * Update rule 15 of cRiderAnim::updateRule: a three-way board-press balance blend.
 *
 * The weight is 2 * (rider +0x274) - 1 (rider at +0x60), clamped to -1..1. Sequence kAID_NoseBalance (28) blends game
 * animations 49 / 48 / 50, any other 60 / 58 / 59 (negative / centre / positive) with cRiderAnim_update3Cycle.
 *
 * @param x  the sequencer
 * @param anim  the sequence (first word: its animation id)
 * @param dt  the time step
 * @return cRiderAnim_update3Cycle's result: 1 when the sequence was expired
 */
int cRiderAnim::onUpdateASYNC_BP_BAL(cAnimSequencer* x, int* anim, float dt)
{
    float centeredSlew = Rider->mSlewed[11].cur;
    centeredSlew = centeredSlew + centeredSlew - 1.0f;
    float w;
    if (centeredSlew >= -1.0f) {
        w = MinOf(centeredSlew, 1.0f);
    } else {
        w = -1.0f;
    }
    int negAnim, cenAnim, posAnim;
    negAnim = 0x3C;
    if (*anim != kAID_NoseBalance) {
        cenAnim = 58; posAnim = 59;
    } else {
        negAnim = 49; cenAnim = 0x30; posAnim = 50;
    }
    return update3Cycle(x, (cAnimSequence*)anim, negAnim, cenAnim, dt, w, posAnim);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onUpdateASYNC_BP_INTO__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
static inline float clamp_4728(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}
/**
 * Update rule 14 of cRiderAnim::updateRule: sets the board-press animation's frame from the rider's press amount.
 *
 * The amount is the rider's (+0x60) +0x268; kAID_NoseOutof (25) and kAID_TailOutof (33) use 1 minus it, clamped to
 * 0..1. Sub-animation 0's time is the amount times the length. Then the blend weight advances by @p dt / 60, expiring
 * the sequence at its end.
 *
 * @param x  the sequencer
 * @param anim  the sequence (first word: its animation id)
 * @param dt  the time step
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::onUpdateASYNC_BP_INTO(cAnimSequencer* x, cAnimSequence* anim, float dt)
{
    float framePercent;
    int animId = anim->SequenceID;
    if (animId == kAID_NoseOutof || animId == kAID_TailOutof) {
        framePercent = clamp_4728(1.0f - Rider->mSlewed[10].cur, 0.0f, 1.0f);
    } else {
        framePercent = Rider->mSlewed[10].cur;
    }
    anim->setSubAnimTime(0, framePercent * anim->SubAnims[0].TotalTime);
    if (anim->updateWeight(dt * (1.0f / 60.0f)) != 0) {
        x->expire(anim);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onUpdateASYNC_BP_PIVOT__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
static inline float clamp_47F0(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}
/**
 * Update rule 13 of cRiderAnim::updateRule: sets the board-press pivot animation's frame from the rider's pivot amount.
 *
 * The amount is |rider +0x280| (rider at +0x60); kAID_TailPivotL (37) and kAID_TailPivotR (38) use 1 minus it. Clamped
 * to 0..1, times the length, it sets sub-animation 0's time. Then the blend weight advances by @p dt / 60, expiring the
 * sequence at its end.
 *
 * @param x  the sequencer
 * @param anim  the sequence (first word: its animation id)
 * @param dt  the time step
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::onUpdateASYNC_BP_PIVOT(cAnimSequencer* x, cAnimSequence* anim, float dt)
{
    float framePercent;
    int animId = anim->SequenceID;
    if (animId == kAID_TailPivotL) {
        framePercent = 1.0f - AbsF(Rider->mSlewed[12].cur);
    } else if (animId == kAID_TailPivotR) {
        framePercent = 1.0f - AbsF(Rider->mSlewed[12].cur);
    } else {
        framePercent = AbsF(Rider->mSlewed[12].cur);
    }
    anim->setSubAnimTime(0, clamp_47F0(framePercent, 0.0f, 1.0f) * anim->SubAnims[0].TotalTime);
    if (anim->updateWeight(dt * (1.0f / 60.0f)) != 0) {
        x->expire(anim);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onUpdateFWD__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
/**
 * Update rule 0 of cRiderAnim::updateRule: advances the animation.
 *
 * Sub-animation 0 advances by @p dt / 60 (cAnimSequence::updateSubAnim); unless that reports the end, the blend weight
 * advances too. When either reports the end the sequence is expired (cAnimSequencer::expire). cRiderAnim::onUpdateHOLD_LAST and
 * cRiderAnim::onUpdateCYCLE have the same code.
 *
 * @param x  the sequencer
 * @param anim  the sequence
 * @param dt  the time step
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::onUpdateFWD(cAnimSequencer* x, cAnimSequence* anim, float dt)
{
    float stepTime = dt * (1.0f / 60.0f);
    int done;
    if (anim->updateSubAnim(0, stepTime) != 0) {
        done = 1;
    } else {
        done = anim->updateWeight(stepTime);
    }
    if (done == 0) {
        return false;
    }
    x->expire(anim);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onUpdateHOLD_LAST__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
/**
 * Update rule 1 of cRiderAnim::updateRule: advances the animation (the same code as cRiderAnim::onUpdateFWD).
 *
 * Sub-animation 0 advances by @p dt / 60; unless that reports the end, the blend weight advances too. When either
 * reports the end the sequence is expired.
 *
 * @param x  the sequencer
 * @param anim  the sequence
 * @param dt  the time step
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::onUpdateHOLD_LAST(cAnimSequencer* x, cAnimSequence* anim, float dt)
{
    float stepTime = dt * (1.0f / 60.0f);
    int done;
    if (anim->updateSubAnim(0, stepTime) != 0) {
        done = 1;
    } else {
        done = anim->updateWeight(stepTime);
    }
    if (done == 0) {
        return false;
    }
    x->expire(anim);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onUpdateCYCLE__10cRiderAnimP14cAnimSequencerP13cAnimSequencef);
#ifdef SKIP_ASM
/**
 * Update rule 2 of cRiderAnim::updateRule: advances the animation (the same code as cRiderAnim::onUpdateFWD).
 *
 * Sub-animation 0 advances by @p dt / 60; unless that reports the end, the blend weight advances too. When either
 * reports the end the sequence is expired.
 *
 * @param x  the sequencer
 * @param anim  the sequence
 * @param dt  the time step
 * @return true when the sequence was expired, else false
 */
bool cRiderAnim::onUpdateCYCLE(cAnimSequencer* x, cAnimSequence* anim, float dt)
{
    float stepTime = dt * (1.0f / 60.0f);
    int done;
    if (anim->updateSubAnim(0, stepTime) != 0) {
        done = 1;
    } else {
        done = anim->updateWeight(stepTime);
    }
    if (done == 0) {
        return false;
    }
    x->expire(anim);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onExpireINTO_AIR__10cRiderAnimP14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Expire rule 1 of cRiderAnim::expireRule: plays animation 287 into the sequencer (cRiderAnimBase_playInto).
 *
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence
 * @return the animation it started (cRiderAnimBase_playInto's result), which cRiderAnim::expireRule records
 */
int cRiderAnim::onExpireINTO_AIR(cAnimSequencer* sequencer, cAnimSequence* sequence)
{
    return playInto(sequencer, sequence, 287);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_onExpireINTO_SPIN_CYC);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Expire rule 2 of cRiderAnim::expireRule: plays the follow-on animation matching the expired one.
 *
 * An into-spin or into-flip anim (straight, or off a rail's BS / FS side) plays its spin or flip cycle (the misty and
 * rodeo intos 273-276 play 293-296) with cRiderAnimBase_playInto. kAID_RSBSIntoFlipBwd goes to kAID_FlipFwdCycle (in
 * retail too). Any other returns kAID_Invalid (438) without playing.
 *
 * @param riderAnim  the rider animation object
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence (first word: its animation id)
 * @return cRiderAnimBase_playInto's result, or kAID_Invalid
 */
// Plays the landing animation that matches the current trick state.
int cRiderAnim::onExpireINTO_SPIN_CYC(cAnimSequencer* sequencer, int* sequence)
{
    switch (*sequence) {
    case kAID_IntoFlipBwd: case kAID_RSFSIntoFlipBwd:
        return playInto(sequencer, (cAnimSequence*)sequence, kAID_FlipBwdCycle);
    case kAID_IntoFlipFwd: case kAID_RSBSIntoFlipBwd: case kAID_RSBSIntoFlipFwd: case kAID_RSFSIntoFlipFwd:
        return playInto(sequencer, (cAnimSequence*)sequence, kAID_FlipFwdCycle);
    case kAID_IntoSpinBS: case kAID_RSBSIntoSpinBS: case kAID_RSFSIntoSpinBS:
        return playInto(sequencer, (cAnimSequence*)sequence, kAID_SpinBSCycle);
    case kAID_IntoSpinFS: case kAID_RSBSIntoSpinFS: case kAID_RSFSIntoSpinFS:
        return playInto(sequencer, (cAnimSequence*)sequence, kAID_SpinFSCycle);
    case kAID_IntoMistyBS:
        return playInto(sequencer, (cAnimSequence*)sequence, kAID_MistyBSCycle);
    case kAID_IntoMistyFS:
        return playInto(sequencer, (cAnimSequence*)sequence, kAID_MistyFSCycle);
    case kAID_IntoRodeoBS:
        return playInto(sequencer, (cAnimSequence*)sequence, kAID_RodeoBSCycle);
    case kAID_IntoRodeoFS:
        return playInto(sequencer, (cAnimSequence*)sequence, kAID_RodeoFSCycle);
    }
    return kAID_Invalid;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_onExpireBLENDTO_AIR);
#ifdef SKIP_ASM
extern "C" int cRiderAnimBase_playBlendIn_4B48(void*, int, int, int) __asm__("cRiderAnimBase_playBlendIn");

/**
 * Expire rule 5 of cRiderAnim::expireRule: blends into an air animation.
 *
 * Plays animation 436 (cRiderAnimBase_playBlendIn) when the object is linked to a front-end rider (+0x64, see
 * cRiderAnim::linkToFERider), otherwise 287.
 *
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence
 * @return cRiderAnimBase_playBlendIn's result
 */
int cRiderAnim::onExpireBLENDTO_AIR(int sequencer, int sequence)
{
    if (FERider != 0) {
        return cRiderAnimBase_playBlendIn_4B48(this, sequencer, sequence, 436);
    }
    return cRiderAnimBase_playBlendIn_4B48(this, sequencer, sequence, 287);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onExpireINTO_CRUISE__10cRiderAnimP14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Expire rule 3 of cRiderAnim::expireRule: plays animation 5 into the sequencer (cRiderAnimBase_playInto).
 *
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence
 * @return the animation it started (cRiderAnimBase_playInto's result), which cRiderAnim::expireRule records
 */
int cRiderAnim::onExpireINTO_CRUISE(cAnimSequencer* sequencer, cAnimSequence* sequence)
{
    return playInto(sequencer, sequence, 5);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onExpireINTO_FL_STAND__10cRiderAnimP14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Expire rule 7 of cRiderAnim::expireRule: plays animation 3 into the sequencer (cRiderAnimBase_playInto).
 *
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence
 * @return the animation it started (cRiderAnimBase_playInto's result), which cRiderAnim::expireRule records
 */
int cRiderAnim::onExpireINTO_FL_STAND(cAnimSequencer* sequencer, cAnimSequence* sequence)
{
    return playInto(sequencer, sequence, 3);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onExpireINTO_RSFS__10cRiderAnimP14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Expire rule 8 of cRiderAnim::expireRule: plays animation 19 into the sequencer (cRiderAnimBase_playInto).
 *
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence
 * @return the animation it started (cRiderAnimBase_playInto's result), which cRiderAnim::expireRule records
 */
int cRiderAnim::onExpireINTO_RSFS(cAnimSequencer* sequencer, cAnimSequence* sequence)
{
    return playInto(sequencer, sequence, 19);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_onExpireINTO_PRESS);
#ifdef SKIP_ASM
extern "C" int cRiderAnimBase_playBlendIn_4BD8(void *, int, int, int) __asm__("cRiderAnimBase_playBlendIn");

/**
 * Expire rule 9 of cRiderAnim::expireRule: blends into a board-press animation.
 *
 * Plays kAID_NoseBalance (cRiderAnimBase_playBlendIn) when the rider's (+0x60) PressMode is kPM_Nose, otherwise
 * kAID_TailBalance.
 *
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence
 * @return cRiderAnimBase_playBlendIn's result
 */
int cRiderAnim::onExpireINTO_PRESS(int sequencer, int sequence)
{
    if (Rider->PressMode == kPM_Nose) {
        return cRiderAnimBase_playBlendIn_4BD8(this, sequencer, sequence, kAID_NoseBalance);
    }
    return cRiderAnimBase_playBlendIn_4BD8(this, sequencer, sequence, kAID_TailBalance);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onExpireBLENDTO_CRUISE__10cRiderAnimP14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Expire rule 4 of cRiderAnim::expireRule: blends into animation 5 (cRiderAnimBase_playBlendIn).
 *
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence
 * @return the animation it started (cRiderAnimBase_playBlendIn's result), which cRiderAnim::expireRule records
 */
int cRiderAnim::onExpireBLENDTO_CRUISE(cAnimSequencer* sequencer, cAnimSequence* sequence)
{
    return playBlendIn(sequencer, sequence, 5);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onExpireBLENDTO_RAIL__10cRiderAnimP14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Expire rule 6 of cRiderAnim::expireRule: blends into a rail animation.
 *
 * kAID_RSBSLandNormal (69) blends into kAID_RSBSBalance, kAID_RSFSLandNormal (70) into kAID_RSFSBalance, any other into
 * kAID_RSBalance (cRiderAnimBase_playBlendIn).
 *
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence (first word: its animation id)
 * @return the animation it started (cRiderAnimBase_playBlendIn's result), which cRiderAnim::expireRule records
 */
int cRiderAnim::onExpireBLENDTO_RAIL(cAnimSequencer* sequencer, cAnimSequence* sequence)
{
    int next;
    switch (sequence->SequenceID) {
    case kAID_RSBSLandNormal:
        next = kAID_RSBSBalance;
        break;
    case kAID_RSFSLandNormal:
        next = kAID_RSFSBalance;
        break;
    default:
        next = kAID_RSBalance;
        break;
    }
    return playBlendIn(sequencer, sequence, next);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", onExpireBLENDTO_GEAR_CYC__10cRiderAnimP14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Expire rule 10 of cRiderAnim::expireRule: blends into animation 434 (cRiderAnimBase_playBlendIn).
 *
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence
 * @return the animation it started (cRiderAnimBase_playBlendIn's result), which cRiderAnim::expireRule records
 */
int cRiderAnim::onExpireBLENDTO_GEAR_CYC(cAnimSequencer* sequencer, cAnimSequence* sequence)
{
    return playBlendIn(sequencer, sequence, 434);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_onExpireNOP);
#ifdef SKIP_ASM
/**
 * Expire rule 0 of cRiderAnim::expireRule: expires the sequence (cAnimSequencer::expire) and plays nothing.
 *
 * @param riderAnim  the rider animation object
 * @param sequencer  the sequencer
 * @param sequence  the expired sequence
 * @return 438, the value cRiderAnim_onExpireINTO_SPIN_CYC also returns when it plays nothing
 */
extern "C" int cRiderAnim_onExpireNOP(int riderAnim, void* sequencer, void* sequence) {
    ((cAnimSequencer*)sequencer)->expire((cAnimSequence*)sequence);
    return 438;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", triggerAnimSound__10cRiderAnimUs);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_PlayAniTag_4CC8(int, cRider *, int) __asm__("PlayAniTag__9cSSXAudioP6cRideri");
extern int gSSXAudio_4CC8 __asm__("gSSXAudio");

/**
 * Plays an animation sound tag for the rider: cSSXAudio::PlayAniTag(gSSXAudio, rider, id & 0xFFFF) when the rider
 * (+0x60) is set.
 *
 * cRiderAnim::checkForSoundEvents calls it.
 *
 * @param soundId  the sound tag
 */
void cRiderAnim::triggerAnimSound(unsigned short soundId)
{
    cRider* rider = Rider;
    int maskedSoundId = soundId & 0xFFFF;
    if (rider != 0) {
        cSSXAudio_PlayAniTag_4CC8(gSSXAudio_4CC8, rider, maskedSoundId);
    }
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", cRiderAnim_mapAIDToGAD);
#ifdef SKIP_ASM
extern "C" int cAIAnimEventMap_mapAIDToGAD_4CF8(int, int, int) __asm__("cAIAnimEventMap_mapAIDToGAD");

/**
 * Maps an AI animation id to the game animation data id for this rider's animation set.
 *
 * The animation filter comes from FERider (its mAnimFilter) when linked to a front-end rider, else from Rider (its
 * mAnimFilter), else 0. The result is cAIAnimEventMap_mapAIDToGAD(cRiderAnimBase::AIAnimEventMap, aid, filter) (On Tour
 * cAIAnimEventMap::mapAIDToGAD). Virtual: slot 4 of cRiderAnim_vtbl.
 *
 * @param aid  the AI animation id (tAIAnimID)
 * @return the game animation id (kGAD_Invalid when the AI animation has none)
 */
int cRiderAnim::mapAIDToGAD(int aid) const
{
    int animFilter;
    cFERider* feRider;
    cRider* rider;

    feRider = FERider;
    animFilter = 0;
    if (feRider != 0) {
        animFilter = feRider->mAnimFilter;
    } else {
        rider = Rider;
        if (rider != 0) {
            animFilter = rider->mAnimFilter;
        }
    }
    return cAIAnimEventMap_mapAIDToGAD_4CF8(cRiderAnimBase::AIAnimEventMap, aid, animFilter);
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", linkToRider__10cRiderAnimP6cRider);
#ifdef SKIP_ASM
/**
 * Attaches the rider animation object to an in-game rider.
 *
 * Sets Rider (+0x60) to @p rider, clears FERider (+0x64) and copies the rider's mAnimModel (+0x780) into +0x54 (On Tour
 * cRiderAnimBase::AnimModel). Called once by cRider::loadRider right after it constructs the object.
 *
 * @param rider  the rider (cRider) to drive
 */
void cRiderAnim::linkToRider(cRider* rider)
{
    FERider = 0;
    Rider = rider;
    AnimModel = rider->mAnimModel;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", linkToFERider__10cRiderAnimP8cFERider);
#ifdef SKIP_ASM
/**
 * Links the rider animation object to a front-end rider instead of a game rider.
 *
 * Stores @p feRider at +0x64, clears the rider pointer +0x60 and copies the word at +8 of @p feRider into +0x54.
 * cFERider::compileModel calls it; cRiderAnim_onExpireBLENDTO_AIR tests +0x64.
 *
 * @param feRider  the front-end rider
 */
void cRiderAnim::linkToFERider(cFERider* feRider)
{
    FERider = feRider;
    Rider = 0;
    AnimModel = feRider->mpAnimModel;
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", writeToReplayFrame__10cRiderAnimP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Writes the rider animation state into a replay frame.
 *
 * Writes the 0x50-byte cRiderAnimState base through the stream's write, then each of the 6 sequencers (8 bytes each,
 * array at +0x50) with cAnimSequencer::writeToReplayFrame. The copy starts at the base, not at the object: the host
 * puts the vptr first. cRiderHandler::writeToReplayFrame calls it.
 *
 * @param stream  the replay frame stream
 */
void cRiderAnim::writeToReplayFrame(cReplayFramePtr* stream)
{
    stream->write((const char*)static_cast<cRiderAnimState*>(this), sizeof(cRiderAnimState));
    for (int i = 0; i < 6; i++) {
        Sequencer[i].writeToReplayFrame(stream);
    }
}
#endif

//100%
INCLUDE_ASM("ai/rideranim", readFromReplayFrame__10cRiderAnimP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the rider animation state from a replay frame.
 *
 * Reads the cRiderAnimState base back through the stream's read, then for each of the 6 sequencers (array at +0x50)
 * drops what it plays (cAnimSequencer::expireAll) and reads it (cAnimSequencer::readFromReplayFrame).
 * cRiderHandler::readFromReplayFrame calls it.
 *
 * @param stream  the replay frame stream
 */
void cRiderAnim::readFromReplayFrame(cReplayFramePtr* stream)
{
    stream->read((char*)static_cast<cRiderAnimState*>(this), sizeof(cRiderAnimState));
    for (int i = 0; i < 6; i++) {
        Sequencer[i].expireAll();
        Sequencer[i].readFromReplayFrame(stream);
    }
}
#endif
