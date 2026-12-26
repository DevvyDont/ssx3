#include "common.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintnetwork.h"
#include "bx/mathconst.h"
#include "libc.h"
#include "main/ssxapp.h"
#include "replay/replay.h"

// The cheat that keeps a rider at the highest uber level: nine counts of boost presses, each ended by a jump
// (m_cheatStateEnterCounts). A handplant starts again after a mistake.
//100%
INCLUDE_ASM("visualfx/cheatfx", __8cCheatFXi);
#ifdef SKIP_ASM
cCheatFX::cCheatFX()
{
    resetStates();
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", _$_8cCheatFX);
#ifdef SKIP_ASM
cCheatFX::~cCheatFX()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", reset__8cCheatFX);
#ifdef SKIP_ASM
void cCheatFX::reset()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", resetStates__8cCheatFX);
#ifdef SKIP_ASM
void cCheatFX::resetStates()
{
    memset(&m_cheatState, 0, sizeof(m_cheatState));
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", update__8cCheatFX);
#ifdef SKIP_ASM
void cCheatFX::update()
{
    if (isComputer()) {
        return;
    }
    if (m_resetStates >= 2) {
        resetStates();
        m_resetStates--;
    }
    updateState();
    SSXApp->BE->getInterface(kInt_Network);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame) {
        m_cheatState.m_state = tCheatState::kCheat_Entering;
    }
    if (m_cheatState.m_state == tCheatState::kCheat_On) {
        mUberLevel = eUS_UltraUber;
        mAllowNaturalAir = (m_cheatState.m_misc >> 1) & 1;      // kCheatBit_NaturalAir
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
    if (mUberLevel != eUS_UltraUber) {
        return;
    }
    if (!(0.0f < mBoostStrength)) {
        return;
    }
    // Pulls the speed up to the boost's highest, and the way the rider goes round to the way the board points.
    float speed = Vec4Length(mVelocity);
    if (speed < mBoostMaxSpeed && speed != 0.0f) {
        mVelocity = Vec4Normalize(mVelocity);
        mVelocity *= mBoostMaxSpeed * mCheatSpeedLerp + speed * (1.0f - mCheatSpeedLerp);
        speed = Vec4Length(mVelocity);
    }
    if (mCheatSteerAlign == 0.0f) {
        return;
    }
    if (!(0.001f < Vec4Length(mGroundForward))) {
        return;
    }
    if (!(0.0001f < Vec4Length(mVelocity))) {
        return;
    }
    mVelocity = Vec4Normalize(mGroundForward) * (speed * mCheatSteerAlign)
        + Vec4Normalize(mVelocity) * (speed * (1.0f - mCheatSteerAlign));
    if (mVelocity.x < 0.0f && mVelocity.x >= 0.0f) {        // never
        mVelocity = t4vect_Origin;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", render__8cCheatFX);
#ifdef SKIP_ASM
void cCheatFX::render()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", updateState__8cCheatFX);
#ifdef SKIP_ASM
void cCheatFX::updateState()
{
    int cheatInput = getInput();
    clearInput();
    if (cheatInput == 0) {
        m_cheatState.m_misc &= ~kCheatBit_Held;
        return;
    }
    if (m_cheatState.m_misc & kCheatBit_Held) {
        return;
    }
    m_cheatState.m_misc |= kCheatBit_Held;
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
            if (m_cheatState.m_count == m_cheatStateEnterCounts[(signed char)m_cheatState.m_index]) {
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
            m_resetStates = 8;
        } else if (cheatInput & kCheatBit_Handplant) {
            m_cheatState.m_misc ^= kCheatBit_NaturalAir;
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", writeToReplayFrame__8cCheatFXP15cReplayFramePtr);
#ifdef SKIP_ASM
void cCheatFX::writeToReplayFrame(cReplayFramePtr* stream)
{
    stream->write((char*)&m_cheatState, sizeof(m_cheatState));
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", readFromReplayFrame__8cCheatFXP15cReplayFramePtr);
#ifdef SKIP_ASM
void cCheatFX::readFromReplayFrame(cReplayFramePtr* stream)
{
    stream->read((char*)&m_cheatState, sizeof(m_cheatState));
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", setCheatInput__8cCheatFXi);
#ifdef SKIP_ASM
void cCheatFX::setCheatInput(int flag)
{
    switch (flag) {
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
INCLUDE_ASM("visualfx/cheatfx", clearInput__8cCheatFX);
#ifdef SKIP_ASM
void cCheatFX::clearInput()
{
    m_cheatState.m_misc &= ~kCheatBit_Inputs;
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", getInput__8cCheatFX);
#ifdef SKIP_ASM
int cCheatFX::getInput()
{
    return m_cheatState.m_misc & kCheatBit_Inputs;
}
#endif

//100%
INCLUDE_ASM("visualfx/cheatfx", func_002F6B48);
#ifdef SKIP_ASM
extern "C" void* func_002F6B48(void* self, ...)
{
    return self;
}
#endif
