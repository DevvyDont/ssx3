#include "common.h"
#include "vu0.h"
#include "render/particle.h"
#include "visualfx/attachedemitterfx.h"
#include "ai/rider.h"
#include "worldpainter/worldpainterquery.h"
#include "visualfx/snowfall.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/transitionobj.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/lensfx.h"
#include "visualfx/avalanche.h"
#include "visualfx/cutscenetransitionman.h"
#include "replay/replay.h"
#include "visualfx/transitionman.h"
#include "visualfx/fog.h"
#include "ai/riderhandler.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "be/be.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "libc.h"
#include "visualfx/splashfx.h"

//100%
INCLUDE_ASM("visualfx/cheatfx", __8cCheatFXi);
#ifdef SKIP_ASM
/**
 * Constructs a rider's cheat-code tracker (cRider is its virtual base); the cheat state starts cleared.
 *
 * In a complete object the cRider virtual base (at +0x10) is built first.
 */
cCheatFX::cCheatFX()
{
    resetStates();
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", _$_8cCheatFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Destroys a rider's cheat-code tracker: restores its vtables, then destroys the virtual cRider base when in
 * charge.
 */
cCheatFX::~cCheatFX()
{
}

#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", cCheatFX_reset__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty reset).
 */
void cCheatFX::reset()
{
}
#endif


//100%
INCLUDE_ASM("visualfx/cheatfx", cCheatFX_resetStates__FPv);
#ifdef SKIP_ASM
/**
 * Clears the cheat state (state, step, count and input bits).
 *
 * @return the cleared state's address (the memset result; On Tour's version returns nothing)
 */
void* cCheatFX::resetStates()
{
    return memset((&m_cheatState.m_state), 0, 4);
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", cCheatFX_update);
#ifdef SKIP_ASM
// PORT: called for effect only; bound by asm label so the call has no value
void cCheatFX_resetStates_v(void* self) __asm__("cCheatFX_resetStates__FPv");
extern "C" void cCheatFX_updateState(cCheatFX* self);


/**
 * Runs the rider's cheat for a tick: reads the entered inputs and, while the cheat is on, applies its rider
 * overrides.
 *
 * The cheat is forced off in network games (state reset to kCheat_Entering). While kCheat_On, the rider is held at
 * uber level eUS_UltraUber with full boost and its speed is pulled toward a set maximum and steered toward its facing
 * direction. The closing test (x < 0 and x >= 0) can never be true, so the velocity reset after it is dead code.
 */
void cCheatFX::update()
{
    if (isComputer() != 0) {
        return;
    }
    if (cCheatFX::m_resetStates >= 2) {
        cCheatFX_resetStates_v(this);
        cCheatFX::m_resetStates--;
    }
    updateState();
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
        m_cheatState.m_state = 0;
    }
    if (m_cheatState.m_state == tCheatState::kCheat_On) {
        mUberLevel = eUS_UltraUber;
        mAllowNaturalAir = (m_cheatState.m_misc >> 1) & 1;
        BoostPowerBar = 1.0f;
        mUberTimer = 60.0f;
        mPowerUpTrickTimer = 60.0f;
        mPowerUpBoostTimer = 60.0f;
        mBoostMode = 0;
    } else {
        mAllowNaturalAir = 1;
        if (mUberLevel != eUS_UltraUber) {
            return;
        }
        mUberLevel = 0;
        BoostPowerBar = 0.0f;
        mUberTimer = 0.0f;
        mPowerUpTrickTimer = 0.0f;
        mPowerUpBoostTimer = 0.0f;
        mBoostMode = 1;
    }
    cRider* curRider = this;
    if (curRider->mUberLevel != eUS_UltraUber) {
        return;
    }
    if (!(0.0f < curRider->mBoostStrength)) {
        return;
    }
    float len = Vec4Length(curRider->mVelocity);
    if (len < curRider->mBoostMaxSpeed && len != 0.0f) {
        curRider->mVelocity = Vec4Normalize(curRider->mVelocity);
        Vec4ScaleInPlace(mVelocity,
                mBoostMaxSpeed * mCheatSpeedLerp + len * (1.0f - mCheatSpeedLerp));
        len = Vec4Length(mVelocity);
    }
    curRider = this;
    if (curRider->mCheatSteerAlign == 0.0f) {
        return;
    }
    if (!(0.001f < Vec4Length(curRider->mGroundForward))) {
        return;
    }
    if (!(0.0001f < Vec4Length(curRider->mVelocity))) {
        return;
    }
    curRider->mVelocity = Vec4Add(Vec4Scale(Vec4Normalize(curRider->mGroundForward),
            len * mCheatSteerAlign),
                     Vec4Scale(Vec4Normalize(mVelocity), len * (1.0f - mCheatSteerAlign)));
    curRider = this;
    if (curRider->mVelocity.x < 0.0f && curRider->mVelocity.x >= 0.0f) {
        curRider->mVelocity = t4vect_Origin;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", cCheatFX_render__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty render).
 */
void cCheatFX::render()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", cCheatFX_updateState);
#ifdef SKIP_ASM
extern "C" void cCheatFX_clearInput(cCheatFX* self);
extern "C" int cCheatFX_getInput(cCheatFX* self);

/**
 * Advances a cheat effect's code state machine (m_cheatState) by this frame's cheat input, then clears the input.
 *
 * The input is cCheatFX_getInput's bits kCheatBit_Boost, kCheatBit_Jump and kCheatBit_Handplant (0x10, 0x20, 0x40) of
 * m_misc (set by cCheatFX_setCheatInput), cleared by cCheatFX_clearInput. With no input it clears the held bit 0 of
 * m_misc; while bit 0 is set further input is ignored, so each press counts once. kCheat_Failed (-1): a handplant
 * starts the code again (state, index, count and misc 0). kCheat_Entering (0): a boost counts up m_count; a jump
 * compares m_count with cCheatFX::m_cheatStateEnterCounts[m_index] and either advances m_index (after kCheatCodeSteps
 * steps, kCheat_On) or drops to kCheat_Failed. kCheat_On (1): a jump and a handplant together set
 * cCheatFX::m_resetStates to 8; otherwise a handplant toggles bit 1 of m_misc. cCheatFX_update calls it.
 */
void cCheatFX::updateState()
{
    int cheatInput = getInput();
    clearInput();
    if (cheatInput == 0) {
        m_cheatState.m_misc &= ~1;
        return;
    }
    if (m_cheatState.m_misc & 1) {
        return;
    }
    m_cheatState.m_misc |= 1;
    switch (m_cheatState.m_state) {
    case tCheatState::kCheat_Failed:
        if (cheatInput & kCheatBit_Handplant) {
            m_cheatState.m_state = tCheatState::kCheat_Entering;
            m_cheatState.m_count = 0;
            m_cheatState.m_index = 0;
            m_cheatState.m_misc = 0;
        }
        break;
    case tCheatState::kCheat_Entering:
        if (cheatInput & kCheatBit_Boost) {
            m_cheatState.m_count++;
        } else if (cheatInput & kCheatBit_Jump) {
            if (m_cheatState.m_count == cCheatFX::m_cheatStateEnterCounts[(signed char)m_cheatState.m_index]) {
                m_cheatState.m_count = 0;
                m_cheatState.m_index++;
                if (m_cheatState.m_index == tCheatState::kCheatCodeSteps) {
                    m_cheatState.m_index = 0;
                    m_cheatState.m_count = 0;
                    m_cheatState.m_state = tCheatState::kCheat_On;
                }
            } else {
                m_cheatState.m_state = tCheatState::kCheat_Failed;
            }
        }
        break;
    case tCheatState::kCheat_On:
        if (cheatInput == (kCheatBit_Jump | kCheatBit_Handplant)) {
            cCheatFX::m_resetStates = 8;
        } else if (cheatInput & kCheatBit_Handplant) {
            m_cheatState.m_misc ^= 2;
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", cCheatFX_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the cheat state (4 bytes) to a replay frame.
 *
 * @param stream  the replay frame (On Tour cReplayFramePtr* data)
 */
void cCheatFX::writeToReplayFrame(cReplayFramePtr* stream)
{
    stream->write((char*)&m_cheatState, 4);
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", cCheatFX_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the cheat state (4 bytes) back from a replay frame.
 *
 * @param stream  the replay frame (On Tour cReplayFramePtr* data)
 */
void cCheatFX::readFromReplayFrame(cReplayFramePtr* stream)
{
    stream->read((char*)&m_cheatState, 4);
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", cCheatFX_setCheatInput);
#ifdef SKIP_ASM
/**
 * Records one of the three cheat-sequence inputs (bits kCheatBit_Boost, kCheatBit_Jump, kCheatBit_Handplant of
 * m_misc) for the next update.
 *
 * The rider code sends them: kCheatInput_Boost on a boost press, kCheatInput_Jump on a jump press,
 * kCheatInput_Handplant from the handplant check. kCheatCodeSteps (9) counted steps that match
 * cCheatFX::m_cheatStateEnterCounts turn the cheat on.
 *
 * @param type  the input, an eCheatInput (On Tour flag)
 */
void cCheatFX::setCheatInput(int type)
{
    switch (type) {
    case kCheatInput_Boost:
        m_cheatState.m_misc |= kCheatBit_Boost;
        break;
    case kCheatInput_Jump:
        m_cheatState.m_misc |= kCheatBit_Jump;
        break;
    case kCheatInput_Handplant:
        m_cheatState.m_misc |= kCheatBit_Handplant;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", cCheatFX_clearInput);
#ifdef SKIP_ASM
/**
 * Clears a cheat effect's pending cheat input (bits 0x10, 0x20, 0x40 of m_cheatState.m_misc).
 *
 * cCheatFX_updateState calls it after reading the input.
 */
void cCheatFX::clearInput()
{
    unsigned char* flagByte = &m_cheatState.m_misc;
    *flagByte &= 0x8f;
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", cCheatFX_getInput);
#ifdef SKIP_ASM
/**
 * Returns a cheat effect's pending cheat input: bits 0x10, 0x20 and 0x40 of m_cheatState.m_misc.
 *
 * cCheatFX_updateState reads it.
 *
 * @return the input bits
 */
int cCheatFX::getInput()
{
    return m_cheatState.m_misc & 0x70;
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", func_002F6B48);
#ifdef SKIP_ASM
/**
 * Returns @p self unchanged.
 *
 * The definition is variadic, so it first spills the argument registers. Nothing in the retail code references it.
 *
 * @return @p self
 */
extern "C" void* func_002F6B48(void* self, ...)
{
    return self;
}
#endif
