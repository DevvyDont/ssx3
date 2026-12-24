#include "common.h"
#include "minmax.h"
#include "vu0.h"
#include "pc_hook.h"
#include "ai/controlcmd.h"
#include "be/beintoption.h"
#include "camera/race/racecontroller.h"
#include "intersect/worldline.h"
#include "camera/camera.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "visualfx/attachedemitterfx.h"
#include "visualfx/boltonfx.h"
#include "sound/ssxaudio.h"
#include "ai/player.h"
#include "bx/math3d.h"
#include "be/beintnewrace.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "visualfx/transitionman.h"
#include "input/ps2pad.h"
#include "units.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "be/belibrary.h"
#include "input/input.h"
#include "replay/playbackman.h"
#include "replay/replay.h"
#include "replay/replaycache.h"
#include "wscript/wscriptman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/hudradar.h"
#include "fe/ovstate.h"
#include "object/flagnode.h"
#include "visualfx/splashfx.h"

#ifdef SKIP_ASM
extern "C" void* MEM_fill(void* dst, int value, int size);
// A start point's position as a point (w = 1): words 2-4 of the record (tPathStartpoint::Pos). Returning one
// constructs it in the caller's result.
struct cRider::tEventStartPos : t4Vector {
    tEventStartPos(const float* startPoint)
    {
        x = startPoint[2];
        y = startPoint[3];
        z = startPoint[4];
        w = 1.0f;
    }
};
#endif

//100%
INCLUDE_ASM("ai/player", cRider_setUbersAllowed);
#ifdef SKIP_ASM
/**
 * Sets which uber tricks the rider may do; 0 also cancels any uber in progress.
 *
 * Stores the flags in mUberFlags (3 by default); 0 also clears mUberLevel and mUberTimer.
 *
 * @param uberAllowedFlags  uber permission flags (On Tour: uberAllowedFlags)
 */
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
INCLUDE_ASM("ai/player", cRider_updateWind);
#ifdef SKIP_ASM
extern "C" float cRenderStateMan_PlayerWindIntensity(int rider);
extern "C" float cRenderStateMan_WindRotation(int rider);



/**
 * Pushes a human rider along the wind of its environment.
 *
 * The wind speed (cRenderStateMan_PlayerWindIntensity x 27.78, capped at 1388.9) and direction (cRenderStateMan_WindRotation, in degrees) come
 * from the rider's environment entry; below 277.78 nothing happens. When the rider's velocity along the wind
 * is lower than the wind speed, the applyBoost virtual gets the wind direction times the difference times
 * 0.015.
 */
void cRider::updateWind()
{
    if (mIsHuman == 0)
        return;
    float maxSpeed = kph2cps(50.0f);
    float speed = kph2cps(cRenderStateMan_PlayerWindIntensity(mAIIndex));
    if (speed > maxSpeed)
        speed = maxSpeed;
    if (speed >= kph2cps(10.0f))
    {
        float ang = deg2rad(cRenderStateMan_WindRotation(mAIIndex));
        t4Vector dir;
        dir.z = 0.0f;
        dir.w = 0.0f;
        int idx = (int)(ang * 81.48733f) & 0x1FF;
        dir.y = cSinCosTable_gSinCosTable[idx];
        dir.x = cSinCosTable_gSinCosTable[idx + 0x80];
        float speedDeficit = speed - Vec4Dot(*(&mVelocity), dir);
        if (speedDeficit > dir.z)
        {
            t4Vector imp = Vec4Scale(Vec4Scale(dir, speedDeficit), 0.015000001f);
            applyBoost(imp);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/player", cRider_updateTestSurface__FPv);
#ifdef SKIP_ASM
/**
 * Debug hook for testing surface types; compiled out, does nothing.
 */
void cRider::updateTestSurface()
{
}
#endif

//100%
INCLUDE_ASM("ai/player", cRider_syncCheckSum);
#ifdef SKIP_ASM
/**
 * Returns a cheap checksum of the rider's state: the float sum of its position and rotation, as bits.
 *
 * Adds mPosition x, y, z and mRotation x, y, z, w (On Tour returns an unsigned int).
 *
 * @return the sum's bit pattern
 */
int cRider::syncCheckSum()
{
    union { float f; int i; } sumBits;
    sumBits.f = mPosition.x + mPosition.y + mPosition.z
        + (mRotation.x + mRotation.y + mRotation.z + mRotation.w);
    return sumBits.i;
}
#endif

//100%
INCLUDE_ASM("ai/player", updatePadVibration);
#ifdef SKIP_ASM
/**
 * Decays a player's two vibration levels and drives the pad's two motors from them.
 *
 * With @p on 0 both levels are zeroed and clearAllVibrations stops the pad. Otherwise level 0 (bump) becomes max(level
 * x 0.9133 - 18.5, 0) and level 1 (rumble) is multiplied by 0.99167; when the pad has two actuators (numActuators),
 * setActuator sets motor 0 to max((rumble - 0.5) x 0.01, (bump - 2) / 972.2, 0) and motor 1 to max((rumble - 70) /
 * 160, (bump - 100) / 5000, 0). Called by cPlayer_vibrationUpdate with &mVibrationBump.
 *
 * @param vibLevels  the two levels (bump, rumble)
 * @param controller  the pad
 * @param on  0 to stop
 */
extern "C" void updatePadVibration(float* vibLevels, cPadDevice* controller, int on)
{
    if (on == 0)
    {
        vibLevels[0] = vibLevels[1] = 0.0f;
        controller->clearAllVibrations();
        return;
    }
    float decayed = vibLevels[0] * 0.91333336f - 18.518518f;
    float clamped = 0.0f;
    if (decayed >= 0.0f)
        clamped = decayed;
    vibLevels[0] = clamped;
    vibLevels[1] *= 0.9916667f;
    if (controller->numActuators() == cPadDevice::kDualShockActuators)
    {
        controller->setActuator(0, MaxOf(MaxOf((vibLevels[1] - 0.5f) * 0.01f,
                                               (vibLevels[0] - 2.0f) / kph2cps(35.0f)), 0.0f));
        controller->setActuator(1, MaxOf(MaxOf((vibLevels[1] - 70.0f) * 0.00625f,
                                               (vibLevels[0] - 100.0f) / 5000.0f), 0.0f));
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/player", cPlayer_cPlayer);
#ifdef SKIP_ASM
/**
 * Constructs a human player: the shared cRider virtual base, the rider handler and cPlayer's fields.
 *
 * g++ builds the cRider (when this is the most derived object) and the cRiderHandler, and installs cPlayer's
 * vtables; the body then clears the pad and the two rumble levels, marks the rider human and adds a replay cache.
 */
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
// g++'s names for ~cAngerFX and ~cDynamicSprayFX, which this destructor calls: retail's dtors are still views
// (visualfx/angerfx.cpp: no member for the +4 buffer yet; visualfx/boardwakefx.cpp: delete[] via cMemMan_free).
__asm__("_$_8cAngerFX = cAngerFX__cAngerFX");
__asm__("_$_15cDynamicSprayFX = cDynamicSprayFX__cDynamicSprayFX");

/**
 * Destroys a player rider: releases its replay cache.
 *
 * g++ then destroys the cRiderHandler base (its parts' destructors) and the cRider virtual base (_$_6cRider)
 * and frees the object when the hidden flags ask.
 */
cPlayer::~cPlayer()
{
    PC_HOOK(replay_cache_remove, this); // PC: an online human's own cache (pc/net/race.cpp)
    SSXApp->Game->Replay->removeCache(ReplayCache);
}
#endif

//100%
INCLUDE_ASM("ai/player", cPlayer_getGrabHeld);
#ifdef SKIP_ASM
int cInput_getState(void*, int) __asm__("cInput_getState__FPvi");
/**
 * Returns which grab input the player holds: the first of input states 31-45 that is set, as 0-14, or -1.
 *
 * Reads Input (+0xDF0) with cInput_getState. cPlayer_getControlCmd packs it into the command in control states 4 and 5.
 *
 * @return the grab index, or -1
 */
int cPlayer::getGrabHeld()
{
    if (cInput_getState(Input, 0x1F))
        return 0;
    if (cInput_getState(Input, 0x20))
        return 1;
    if (cInput_getState(Input, 33))
        return 2;
    if (cInput_getState(Input, 34))
        return 3;
    if (cInput_getState(Input, 35))
        return 4;
    if (cInput_getState(Input, 36))
        return 5;
    if (cInput_getState(Input, 37))
        return 6;
    if (cInput_getState(Input, 38))
        return 7;
    if (cInput_getState(Input, 39))
        return 8;
    if (cInput_getState(Input, 40))
        return 9;
    if (cInput_getState(Input, 41))
        return 10;
    if (cInput_getState(Input, 42))
        return 11;
    if (cInput_getState(Input, 43))
        return 12;
    if (cInput_getState(Input, 44))
        return 13;
    if (cInput_getState(Input, 45))
        return 14;
    return -1;
}
#endif

//100%
INCLUDE_ASM("ai/player", cPlayer_getUberGrindHeld);
#ifdef SKIP_ASM
/**
 * Returns which uber-grind input the player holds: the first of input states 27-30 that is set, as 0-3, or -1.
 *
 * cPlayer_getControlCmd packs it into the command in control states 7 and 12.
 *
 * @return the grind index, or -1
 */
int cPlayer::getUberGrindHeld()
{
    if (cInput_getState(Input, 27))
        return 0;
    if (cInput_getState(Input, 0x1C))
        return 1;
    if (cInput_getState(Input, 29))
        return 2;
    if (cInput_getState(Input, 0x1E))
        return 3;
    return -1;
}
#endif

//100%
INCLUDE_ASM("ai/player", cPlayer_vibrationReset__FPv);
#ifdef SKIP_ASM
/**
 * Clears the player's two vibration levels, mVibrationBump and mVibrationRumble (cRider virtual slot 16).
 */
void cPlayer::vibrationReset()
{
    mVibrationRumble = 0.0f;
    mVibrationBump = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/player", cPlayer_vibrationBump);
#ifdef SKIP_ASM
/**
 * Raises the player's bump vibration level (mVibrationBump) to @p val when that is higher (cRider virtual slot 17).
 *
 * @param val  the bump strength
 */
void cPlayer::vibrationBump(float val)
{
    mVibrationBump = MaxOf(val, mVibrationBump);
}
#endif

//100%
INCLUDE_ASM("ai/player", cPlayer_vibrationRumble__FPvf);
#ifdef SKIP_ASM
/**
 * Sets the player's rumble vibration level (mVibrationRumble) to @p val (cRider virtual slot 18).
 *
 * @param val  the rumble strength
 */
void cPlayer::vibrationRumble(float val)
{
    mVibrationRumble = val;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/player", cPlayer_vibrationUpdate);
#ifdef SKIP_ASM
static inline bool riderInRange_1278E8(int v)
{
    return v != 0 && v < 10;
}

/**
 * Updates the player's pad vibration once a frame (cRider virtual slot 19).
 *
 * Only with a Pad. Vibration stays on when the option interface (cBE_getInterface kind 1, cBENewPlayerInterface_getUseDualShock) allows it for
 * the rider's AI index and the replay's first word is not 1-9; then updatePadVibration decays the levels and drives the pad.
 */
void cPlayer::vibrationUpdate()
{
    cPlayer* player = (cPlayer*)this;
    if (player->Pad != 0)
    {
        int flag = 0;
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        if (iface->getUseDualShock(player->getAIIndex()) != 0)
        {
            flag = !riderInRange_1278E8(*(int*)SSXApp->Game->Replay);
        }
        updatePadVibration(&player->mVibrationBump, player->Pad, flag);
    }
}
#endif

//100%
INCLUDE_ASM("ai/player", cPlayer_getControlCmd);
#ifdef SKIP_ASM
// One frame of pad input packed for the rider's current state (cRider_getControlState); each state has its own layout.
// Buttons are 1 bit, analog values are 0..31 in 6 bits.
/**
 * Fills this frame's control command from the player's pad, packed for the rider's current control state, and records
 * it for replays.
 *
 * Zeroes the 8-byte command, then switches on the control state of the rider at +0x18 (cRider_getControlState, On Tour
 * getControlState). Each state packs its own layout (the low 12 bits stay zero): buttons (cInput_getState on the pad at
 * +0xDF0, 1 bit each) and analog values (cInput_getValue * 31, 6 bits each). CS_NaturalAir and CS_Spin also pack
 * cPlayer_getGrabHeld's value and CS_Railslide and CS_UberGrind cPlayer_getUberGrindHeld's (8 bits each); CS_Spin adds
 * a three-way value from axis 3 (-1 below -0.5, 1 above 0.5, else 0); CS_Handplant packs two buttons and an analog
 * value, CS_Wipeout two buttons, CS_Gate and CS_FinishLine one analog value and CS_Void nothing. When a replay recorder
 * is attached (+0xDF8) the command is passed to cReplayCache_updateControlCmd.
 *
 * @param cmd  receives the packed command (On Tour tControlCmd)
 */
// Reads the pad into the input record for the rider's state, and records it for replays.
void cPlayer::getControlCmd(tControlCmd& cmd)
{
    MEM_fill(&cmd, 0, 8);
    switch (getControlState()) {
    case CS_Cruise: {
        float k = 31.0f;
        cmd.CruiseCmd.Reset = cInput_getState(Input, 46);
        cmd.CruiseCmd.Handplant = cInput_getState(Input, 25);
        cmd.CruiseCmd.JumpPressed = cInput_getState(Input, 17);
        cmd.CruiseCmd.JumpHeld = cInput_getState(Input, 18);
        cmd.CruiseCmd.BoostPressed = cInput_getState(Input, 19);
        cmd.CruiseCmd.BoostHeld = cInput_getState(Input, 20);
        cmd.CruiseCmd.AttackLeft = cInput_getState(Input, 5);
        cmd.CruiseCmd.AttackRight = cInput_getState(Input, 6);
        cmd.CruiseCmd.CruiseTurn = (int)(Input->getValue(0) * k);
        cmd.CruiseCmd.CruiseCrouch = (int)(Input->getValue(1) * k);
        cmd.CruiseCmd.CruiseBrake = (int)(Input->getValue(2) * k);
        cmd.CruiseCmd.BoardPress = (int)(Input->getValue(3) * k);
        break;
    }
    case CS_Handplant:
        cmd.HandplantCmd.Reset = cInput_getState(Input, 46);
        cmd.HandplantCmd.Handplant = cInput_getState(Input, 25);
        cmd.HandplantCmd.HandplantBalance = (int)(Input->getValue(0x18) * 31.0f);
        break;
    case CS_BoardPress: {
        float k = 31.0f;
        cmd.BoardPressCmd.Reset = cInput_getState(Input, 46);
        cmd.BoardPressCmd.BoostPressed = cInput_getState(Input, 19);
        cmd.BoardPressCmd.BoostHeld = cInput_getState(Input, 20);
        cmd.BoardPressCmd.JumpPressed = cInput_getState(Input, 17);
        cmd.BoardPressCmd.JumpHeld = cInput_getState(Input, 18);
        cmd.BoardPressCmd.OllieHeld = cInput_getState(Input, 22);
        cmd.BoardPressCmd.RailBalance = (int)(Input->getValue(23) * k);
        cmd.BoardPressCmd.CruiseTurn = (int)(Input->getValue(0) * k);
        cmd.BoardPressCmd.BoardPress = (int)(Input->getValue(3) * k);
        cmd.BoardPressCmd.BoardPivot = (int)(Input->getValue(4) * k);
        break;
    }
    case CS_Gate:
        cmd.GateCmd.Anticipate = (int)(Input->getValue(26) * 31.0f);
        break;
    case CS_Railslide: {
        float k = 31.0f;
        cmd.RailslideCmd.Reset = cInput_getState(Input, 46);
        cmd.RailslideCmd.JumpPressed = cInput_getState(Input, 17);
        cmd.RailslideCmd.JumpHeld = cInput_getState(Input, 18);
        cmd.RailslideCmd.BoostPressed = cInput_getState(Input, 19);
        cmd.RailslideCmd.BoostHeld = cInput_getState(Input, 20);
        cmd.RailslideCmd.UberGrindID = getUberGrindHeld();
        cmd.RailslideCmd.RailBalance = (int)(Input->getValue(23) * k);
        cmd.RailslideCmd.RailSpin = (int)(Input->getValue(13) * k);
        cmd.RailslideCmd.BoardPress = (int)(Input->getValue(3) * k);
        break;
    }
    case CS_UberGrind:
        cmd.UberGrindCmd.Reset = cInput_getState(Input, 46);
        cmd.UberGrindCmd.BoostPressed = cInput_getState(Input, 19);
        cmd.UberGrindCmd.BoostHeld = cInput_getState(Input, 20);
        cmd.UberGrindCmd.UberGrindID = getUberGrindHeld();
        cmd.UberGrindCmd.RailBalance = (int)(Input->getValue(23) * 31.0f);
        break;
    case CS_Prewind: {
        float k = 31.0f;
        cmd.PrewindCmd.Reset = cInput_getState(Input, 46);
        cmd.PrewindCmd.JumpHeld = cInput_getState(Input, 18);
        cmd.PrewindCmd.BoostHeld = cInput_getState(Input, 20);
        cmd.PrewindCmd.PrewindSpin = (int)(Input->getValue(8) * k);
        cmd.PrewindCmd.PrewindFlip = (int)(Input->getValue(9) * k);
        cmd.PrewindCmd.PrewindTurn = (int)(Input->getValue(7) * k);
        cmd.PrewindCmd.RailBalance = (int)(Input->getValue(23) * k);
        break;
    }
    case CS_Bump: {
        float k = 31.0f;
        cmd.BumpCmd.Reset = cInput_getState(Input, 46);
        cmd.BumpCmd.BoostPressed = cInput_getState(Input, 19);
        cmd.BumpCmd.BoostHeld = cInput_getState(Input, 20);
        cmd.BumpCmd.CruiseTurn = (int)(Input->getValue(0) * k);
        cmd.BumpCmd.RailBalance = (int)(Input->getValue(23) * k);
        break;
    }
    case CS_NaturalAir: {
        float k = 31.0f;
        cmd.NaturalAirCmd.Reset = cInput_getState(Input, 46);
        cmd.NaturalAirCmd.Handplant = cInput_getState(Input, 25);
        cmd.NaturalAirCmd.AttackLeft = cInput_getState(Input, 5);
        cmd.NaturalAirCmd.AttackRight = cInput_getState(Input, 6);
        cmd.NaturalAirCmd.GrabID = getGrabHeld();
        cmd.NaturalAirCmd.CruiseTurn = (int)(Input->getValue(0) * k);
        cmd.NaturalAirCmd.CruiseCrouch = (int)(Input->getValue(1) * k);
        break;
    }
    case CS_Spin: {
        float k = 31.0f;
        cmd.SpinCmd.Reset = cInput_getState(Input, 46);
        cmd.SpinCmd.Handplant = cInput_getState(Input, 25);
        cmd.SpinCmd.Tweak = cInput_getState(Input, 21);
        cmd.SpinCmd.LateSpin = cInput_getState(Input, 0xC);
        cmd.SpinCmd.GrabID = getGrabHeld();
        cmd.SpinCmd.SpinAdjust = (int)(Input->getValue(0xE) * k);
        cmd.SpinCmd.FlipAdjust = (int)(Input->getValue(0xF) * k);
        cmd.SpinCmd.AirAdjRotLR = (int)(Input->getValue(11) * k);
        cmd.SpinCmd.AirAdjRotFB = (int)(Input->getValue(10) * k);
        float axisValue = Input->getValue(3);
        int axisDir;
        if (-0.5f <= axisValue) {
            axisDir = 0.5f < axisValue;
        } else {
            axisDir = -1;
        }
        cmd.SpinCmd.BoardPress = axisDir;
        break;
    }
    case CS_Wipeout:
        cmd.WipeoutCmd.Reset = cInput_getState(Input, 46);
        cmd.WipeoutCmd.Recover = cInput_getState(Input, 0x10);
        break;
    case CS_FinishLine:
        cmd.FinishLineCmd.CruiseTurn = (int)(Input->getValue(0) * 31.0f);
        break;
    case CS_Void:
        break;
    }
    if (ReplayCache) {
        ReplayCache->updateControlCmd(cmd);
    }
}
#endif

//100%
INCLUDE_ASM("ai/player", cPlayer_writeToReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Writes the player controller's state into a replay frame: only its cRiderHandler part (cPlayer records nothing
 * of its own).
 *
 * @param data  the replay frame
 */
void cPlayer::writeToReplayFrame(cReplayFramePtr* data)
{
    cRiderHandler::writeToReplayFrame(data);
}
#endif

//100%
INCLUDE_ASM("ai/player", cPlayer_readFromReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Restores the player controller's state from a replay frame: only its cRiderHandler part (cPlayer reads nothing
 * of its own).
 *
 * @param data  the replay frame
 */
void cPlayer::readFromReplayFrame(cReplayFramePtr* data)
{
    cRiderHandler::readFromReplayFrame(data);
}
#endif
