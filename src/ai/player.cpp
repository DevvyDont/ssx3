#include "common.h"
#include "minmax.h"
#include "pc_hook.h"
#include "units.h"
#include "vu0.h"
#include "ai/controlcmd.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "mem/memfill.h"
#include "input/input.h"
#include "input/ps2pad.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "object/flagnode.h" // cSinCosTable
#include "replay/replay.h"
#include "replay/replaycache.h"
#include "visualfx/renderstateman.h"


//100%
INCLUDE_ASM("ai/player", setUbersAllowed__6cRideri);
#ifdef SKIP_ASM
/** Which ubers the rules allow: bit 0 in the air, bit 1 on rails. None at all also ends the one in progress. */
void cRider::setUbersAllowed(int uberAllowedFlags)
{
    mUberFlags = uberAllowedFlags;
    if (uberAllowedFlags == 0) {
        mUberLevel = 0;
        mUberTimer = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ai/player", updateWind__6cRider);
#ifdef SKIP_ASM
/** The wind of the world pushes a player along until the player is as fast as the wind. */
void cRider::updateWind()
{
    if (!mIsHuman)
        return;
    const float minSpeed = kph2cps(10.0f);
    float maxSpeed = kph2cps(50.0f);
    float windSpeed = kph2cps(cRenderStateMan::PlayerWindIntensity(mAIIndex));
    if (windSpeed > maxSpeed)
        windSpeed = maxSpeed;
    if (windSpeed >= minSpeed) {
        float rotation = deg2rad(cRenderStateMan::WindRotation(mAIIndex));
        t4Vector windDir;
        windDir.z = 0.0f;
        windDir.w = 0.0f;
        int step = (int)(rotation * (512.0f / 6.2831855f)) & 511; // the table has 512 steps a turn
        windDir.y = cSinCosTable_gSinCosTable[step];
        windDir.x = cSinCosTable_gSinCosTable[step + 128];
        float diff = windSpeed - Vec4Dot(mVelocity, windDir);
        if (diff > windDir.z) { // 0
            const float drag = 0.9f * kUpdateTime;
            t4Vector boost = windDir * diff * drag;
            applyBoost(boost);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/player", updateTestSurface__6cRider);
#ifdef SKIP_ASM
/** A debug function, empty in retail. */
void cRider::updateTestSurface()
{
}
#endif

//100%
INCLUDE_ASM("ai/player", syncCheckSum__6cRider);
#ifdef SKIP_ASM
/** The rider's part of cAI::syncCheckSum: where it is and how it is turned, added up as floats and returned as bits. */
int cRider::syncCheckSum()
{
    union { float f; int i; } sum;
    sum.f = mPosition.x + mPosition.y + mPosition.z + (mRotation.x + mRotation.y + mRotation.z + mRotation.w);
    return sum.i;
}
#endif

//100%
INCLUDE_ASM("ai/player", updatePadVibration);
#ifdef SKIP_ASM
/** Lets the two levels die down, a bump at once and a rumble over seconds, and sets the pad's two motors by them. */
extern "C" void updatePadVibration(float* vibLevels, cPadDevice* controller, int on)
{
    if (!on) {
        vibLevels[0] = vibLevels[1] = 0.0f;
        controller->clearAllVibrations();
        return;
    }
    float bump = vibLevels[0] * 0.91333336f - 18.518518f;
    float newBump = 0.0f;
    if (bump >= 0.0f)
        newBump = bump;
    vibLevels[0] = newBump;
    vibLevels[1] *= 0.9916667f;
    if (controller->numActuators() == cPadDevice::kDualShockActuators) {
        controller->setActuator(0, MaxOf(MaxOf((vibLevels[1] - 0.5f) * 0.01f, (vibLevels[0] - 2.0f) / kph2cps(35.0f)),
                                         0.0f));
        controller->setActuator(1, MaxOf(MaxOf((vibLevels[1] - 70.0f) * 0.00625f, (vibLevels[0] - 100.0f) / 5000.0f),
                                         0.0f));
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/player", cPlayer_cPlayer);
#ifdef SKIP_ASM
cPlayer::cPlayer()
{
    Pad = 0;
    mVibrationBump = 0;
    mVibrationRumble = 0;
    mIsHuman = true;
    ReplayCache = (cReplayCache*)SSXApp->Game->Replay->addCache();
}
#endif

//100%
INCLUDE_ASM("ai/player", _$_7cPlayer);
#ifdef SKIP_ASM
// g++'s names for two effects' destructors, which this one calls (visualfx/angerfx.cpp, dynamicsprayfx.cpp).
__asm__("_$_8cAngerFX = cAngerFX__cAngerFX");
__asm__("_$_15cDynamicSprayFX = cDynamicSprayFX__cDynamicSprayFX");

cPlayer::~cPlayer()
{
    PC_HOOK(replay_cache_remove, this); // PC: an online human's own cache (pc/net/race.cpp)
    SSXApp->Game->Replay->removeCache(ReplayCache);
}
#endif

//100%
INCLUDE_ASM("ai/player", getGrabHeld__7cPlayer);
#ifdef SKIP_ASM
/** The grab the player holds, 0 to 14, or -1. */
int cPlayer::getGrabHeld()
{
    if (Input->getState(kIS_Trick1))
        return 0;
    if (Input->getState(kIS_Trick2))
        return 1;
    if (Input->getState(kIS_Trick3))
        return 2;
    if (Input->getState(kIS_Trick4))
        return 3;
    if (Input->getState(kIS_Trick5))
        return 4;
    if (Input->getState(kIS_Trick6))
        return 5;
    if (Input->getState(kIS_Trick7))
        return 6;
    if (Input->getState(kIS_Trick8))
        return 7;
    if (Input->getState(kIS_Trick9))
        return 8;
    if (Input->getState(kIS_Trick10))
        return 9;
    if (Input->getState(kIS_Trick11))
        return 10;
    if (Input->getState(kIS_Trick12))
        return 11;
    if (Input->getState(kIS_Trick13))
        return 12;
    if (Input->getState(kIS_Trick14))
        return 13;
    if (Input->getState(kIS_Trick15))
        return 14;
    return -1;
}
#endif

//100%
INCLUDE_ASM("ai/player", getUberGrindHeld__7cPlayer);
#ifdef SKIP_ASM
/** The uber grind the player holds, 0 to 3, or -1. */
int cPlayer::getUberGrindHeld()
{
    if (Input->getState(kIS_UberGrind1))
        return 0;
    if (Input->getState(kIS_UberGrind2))
        return 1;
    if (Input->getState(kIS_UberGrind3))
        return 2;
    if (Input->getState(kIS_UberGrind4))
        return 3;
    return -1;
}
#endif

//100%
INCLUDE_ASM("ai/player", vibrationReset__7cPlayer);
#ifdef SKIP_ASM
void cPlayer::vibrationReset()
{
    mVibrationRumble = 0.0f;
    mVibrationBump = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/player", vibrationBump__7cPlayerf);
#ifdef SKIP_ASM
void cPlayer::vibrationBump(float val)
{
    mVibrationBump = MaxOf(val, mVibrationBump);
}
#endif

//100%
INCLUDE_ASM("ai/player", vibrationRumble__7cPlayerf);
#ifdef SKIP_ASM
void cPlayer::vibrationRumble(float val)
{
    mVibrationRumble = val;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/player", vibrationUpdate__7cPlayer);
#ifdef SKIP_ASM
/** Shakes the pad, if the player wants that and this is no replay. */
void cPlayer::vibrationUpdate()
{
    if (Pad) {
        int on = 0;
        cBENewPlayerInterface* playerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        if (playerInt->getUseDualShock(getAIIndex()))
            on = !SSXApp->Game->Replay->isPlayback();
        updatePadVibration(&mVibrationBump, Pad, on);
    }
}
#endif

//100%
INCLUDE_ASM("ai/player", getControlCmd__7cPlayerR11tControlCmd);
#ifdef SKIP_ASM
/** The tick's command: the inputs that mean something in the rider's control state. The replay keeps it. */
void cPlayer::getControlCmd(tControlCmd& _cmd)
{
    MEM_fill(&_cmd, 0, sizeof(_cmd));
    switch (getControlState()) {
    case CS_Cruise: {
        tCruiseCmd& cmd = _cmd.CruiseCmd;
        cmd.Reset = Input->getState(kIS_ResetPath);
        cmd.Handplant = Input->getState(kIS_Handplant);
        cmd.JumpPressed = Input->getState(kIS_JumpPressed);
        cmd.JumpHeld = Input->getState(kIS_JumpHeld);
        cmd.BoostPressed = Input->getState(kIS_BoostPressed);
        cmd.BoostHeld = Input->getState(kIS_BoostHeld);
        cmd.AttackLeft = Input->getState(kIS_AttackLeft);
        cmd.AttackRight = Input->getState(kIS_AttackRight);
        cmd.setCruiseTurn(Input->getValue(kIS_CruiseTurn));
        cmd.setCruiseCrouch(Input->getValue(kIS_CruiseCrouch));
        cmd.setCruiseBrake(Input->getValue(kIS_CruiseBrake));
        cmd.setBoardPress(Input->getValue(kIS_BoardPress));
        break;
    }
    case CS_Handplant: {
        tHandplantCmd& cmd = _cmd.HandplantCmd;
        cmd.Reset = Input->getState(kIS_ResetPath);
        cmd.Handplant = Input->getState(kIS_Handplant);
        cmd.setHandplantBalance(Input->getValue(kIS_HandplantBalance));
        break;
    }
    case CS_BoardPress: {
        tBoardPressCmd& cmd = _cmd.BoardPressCmd;
        cmd.Reset = Input->getState(kIS_ResetPath);
        cmd.BoostPressed = Input->getState(kIS_BoostPressed);
        cmd.BoostHeld = Input->getState(kIS_BoostHeld);
        cmd.JumpPressed = Input->getState(kIS_JumpPressed);
        cmd.JumpHeld = Input->getState(kIS_JumpHeld);
        cmd.OllieHeld = Input->getState(kIS_OllieHeld);
        cmd.setRailBalance(Input->getValue(kIS_RailBalance));
        cmd.setCruiseTurn(Input->getValue(kIS_CruiseTurn));
        cmd.setBoardPress(Input->getValue(kIS_BoardPress));
        cmd.setBoardPivot(Input->getValue(kIS_BoardPivot));
        break;
    }
    case CS_Gate: {
        tGateCmd& cmd = _cmd.GateCmd;
        cmd.setAnticipate(Input->getValue(kIS_GateAnticipate));
        break;
    }
    case CS_Railslide: {
        tRailslideCmd& cmd = _cmd.RailslideCmd;
        cmd.Reset = Input->getState(kIS_ResetPath);
        cmd.JumpPressed = Input->getState(kIS_JumpPressed);
        cmd.JumpHeld = Input->getState(kIS_JumpHeld);
        cmd.BoostPressed = Input->getState(kIS_BoostPressed);
        cmd.BoostHeld = Input->getState(kIS_BoostHeld);
        cmd.UberGrindID = getUberGrindHeld();
        cmd.setRailBalance(Input->getValue(kIS_RailBalance));
        cmd.setRailSpin(Input->getValue(kIS_RailSpin));
        cmd.setBoardPress(Input->getValue(kIS_BoardPress));
        break;
    }
    case CS_UberGrind: {
        tUberGrindCmd& cmd = _cmd.UberGrindCmd;
        cmd.Reset = Input->getState(kIS_ResetPath);
        cmd.BoostPressed = Input->getState(kIS_BoostPressed);
        cmd.BoostHeld = Input->getState(kIS_BoostHeld);
        cmd.UberGrindID = getUberGrindHeld();
        cmd.setRailBalance(Input->getValue(kIS_RailBalance));
        break;
    }
    case CS_Prewind: {
        tPrewindCmd& cmd = _cmd.PrewindCmd;
        cmd.Reset = Input->getState(kIS_ResetPath);
        cmd.JumpHeld = Input->getState(kIS_JumpHeld);
        cmd.BoostHeld = Input->getState(kIS_BoostHeld);
        cmd.setPrewindSpin(Input->getValue(kIS_PrewindSpin));
        cmd.setPrewindFlip(Input->getValue(kIS_PrewindFlip));
        cmd.setPrewindTurn(Input->getValue(kIS_PrewindTurn));
        cmd.setRailBalance(Input->getValue(kIS_RailBalance));
        break;
    }
    case CS_Bump: {
        tBumpCmd& cmd = _cmd.BumpCmd;
        cmd.Reset = Input->getState(kIS_ResetPath);
        cmd.BoostPressed = Input->getState(kIS_BoostPressed);
        cmd.BoostHeld = Input->getState(kIS_BoostHeld);
        cmd.setCruiseTurn(Input->getValue(kIS_CruiseTurn));
        cmd.setRailBalance(Input->getValue(kIS_RailBalance));
        break;
    }
    case CS_NaturalAir: {
        tNaturalAirCmd& cmd = _cmd.NaturalAirCmd;
        cmd.Reset = Input->getState(kIS_ResetPath);
        cmd.Handplant = Input->getState(kIS_Handplant);
        cmd.AttackLeft = Input->getState(kIS_AttackLeft);
        cmd.AttackRight = Input->getState(kIS_AttackRight);
        cmd.GrabID = getGrabHeld();
        cmd.setCruiseTurn(Input->getValue(kIS_CruiseTurn));
        cmd.setCruiseCrouch(Input->getValue(kIS_CruiseCrouch));
        break;
    }
    case CS_Spin: {
        tSpinCmd& cmd = _cmd.SpinCmd;
        cmd.Reset = Input->getState(kIS_ResetPath);
        cmd.Handplant = Input->getState(kIS_Handplant);
        cmd.Tweak = Input->getState(kIS_Tweak);
        cmd.LateSpin = Input->getState(kIS_LateSpin);
        cmd.GrabID = getGrabHeld();
        cmd.setSpinAdjust(Input->getValue(kIS_Spin));
        cmd.setFlipAdjust(Input->getValue(kIS_Flip));
        cmd.setAirAdjRotLR(Input->getValue(kIS_AirAdjRotLR));
        cmd.setAirAdjRotFB(Input->getValue(kIS_AirAdjRotFB));
        cmd.setBoardPress(Input->getValue(kIS_BoardPress));
        break;
    }
    case CS_Wipeout: {
        tWipeoutCmd& cmd = _cmd.WipeoutCmd;
        cmd.Reset = Input->getState(kIS_ResetPath);
        cmd.Recover = Input->getState(kIS_WipeoutRecover);
        break;
    }
    case CS_FinishLine: {
        tFinishLineCmd& cmd = _cmd.FinishLineCmd;
        cmd.setCruiseTurn(Input->getValue(kIS_CruiseTurn));
        break;
    }
    case CS_Void:
        break;
    }
    if (ReplayCache)
        ReplayCache->updateControlCmd(_cmd);
}
#endif

//100%
INCLUDE_ASM("ai/player", writeToReplayFrame__7cPlayerP15cReplayFramePtr);
#ifdef SKIP_ASM
void cPlayer::writeToReplayFrame(cReplayFramePtr* data)
{
    cRiderHandler::writeToReplayFrame(data);
}
#endif

//100%
INCLUDE_ASM("ai/player", readFromReplayFrame__7cPlayerP15cReplayFramePtr);
#ifdef SKIP_ASM
void cPlayer::readFromReplayFrame(cReplayFramePtr* data)
{
    cRiderHandler::readFromReplayFrame(data);
}
#endif
