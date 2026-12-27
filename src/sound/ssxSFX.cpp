#include "common.h"
#include "pc_hook.h"
#include "minmax.h"
#include "eefpu.h"
#include "fakematch.h"
#include "libc.h"
#include "bx/math3d.h"
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/hudfx.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintmission.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "ealib/snd.h"
#include "fe/ovstate.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#include "main/ssxappdtor.h"
#include "object/instancenode.h"
#include "replay/replay.h"
#include "seg/libgcc.h"
#include "sound/audiointerface.h"
#include "sound/icepick/worldsound.h"
#include "sound/icepick/worldtriggermanager.h"
#include "sound/ssxaudio.h"
#include "sound/ssxaudiohelpers.h"
#include "world/instancerecord.h"

// cSSXAudio's sound effects: the board, the wind, landings and wipeouts, hits, boost and uber sounds, menus, sounds of
// world objects. Several functions were first matched in the forks of peak3project and candidtheartist (GitHub).

//100%
INCLUDE_ASM("sound/ssxSFX", evaluate__10AudioTablef);
#ifdef SKIP_ASM
// The curve's value at x, straight lines between its five points and flat outside them.
float AudioTable::evaluate(float x)
{
    for (int i = 1; i < 5; i++) {
        if (this->x[i - 1] <= x && x < this->x[i]) {
            float scaledRise = (x - this->x[i - 1]) * (y[i] - y[i - 1]);
            return y[i - 1] + scaledRise / (this->x[i] - this->x[i - 1]);
        }
    }
    if (x < this->x[0]) {
        return y[0];
    }
    if (this->x[4] <= x) {
        return y[4];
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", evaluateByIndex__10AudioTableif);
#ifdef SKIP_ASM
float AudioTable::evaluateByIndex(int i, float inputValue)
{
    return gAudioTables[i].evaluate(inputValue);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", GetGruntVol__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// A grunt is as loud as the rider is fast, 0 .. 127.
int cSSXAudio::GetGruntVol(cRider* rider)
{
    int volume = (int)AudioTable::evaluateByIndex(3, Vec4Length(*rider->getVelocity()));
    if (volume > 127) {
        volume = 127;
    }
    if (volume < 0) {
        volume = 0;
    }
    return volume;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", SFX_Play2D__9cSSXAudioii);
#ifdef SKIP_ASM
// A sound without a place, at the volume of the effects.
int cSSXAudio::SFX_Play2D(int bank, int patch)
{
    SFX_Begin(bank, patch);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    return SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", SetCurTrickPower__9cSSXAudioP6cRiderf);
#ifdef SKIP_ASM
// The power of the trick a rider is doing, for the crowd's cheers. Only the riders a view follows count.
void cSSXAudio::SetCurTrickPower(cRider* rider, float value)
{
    if (GetFocusRider(0) == rider) {
        mCurTrickPower[0] = value;
    } else if (GetNumViews() == 2 && GetFocusRider(1) == rider) {
        mCurTrickPower[1] = value;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", GetTrickPowerLevel__9cSSXAudioiPiT2);
#ifdef SKIP_ASM
// How big the trick of a view's rider is: 0 .. 2, or 3 for none. Only the last three seconds before the landing count.
int cSSXAudio::GetTrickPowerLevel(int view, int* pitchScale, int* volumeScale)
{
    int level = 3;
    cRider* rider = GetFocusRider(view);
    if (rider->getMotionState() != MS_Air) {
        return 3;
    }
    float trickPower = mCurTrickPower[view];
    float airTimeLeft;
    if (rider->mAirPredictor->isSimDone()) {
        airTimeLeft = rider->mAirPredictor->TotalAirTime - rider->mAirPredictor->CurAirTime;
    } else {
        airTimeLeft = 4.0f;
    }
    if (airTimeLeft <= 3.0f && trickPower > 0.0f) {
        if (trickPower < 0.25f) {
            level = 0;
        } else if (trickPower < 0.5f) {
            level = 1;
        } else {
            level = 2;
        }
    }
    return level;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BeginWind__9cSSXAudio);
#ifdef SKIP_ASM
// The wind in a long jump: a loop whose volume UpdateAirTimeVolume sets. HandleWind does nothing, but EndWind finds the
// loop by it.
void cSSXAudio::BeginWind()
{
    if (mWindPlaying) {
        return;
    }
    SFX_Begin(kBANK_Main, 32);
    OPTS_VolControl(&mWindVolume);
    OPTS_CloseOnEnd(false);
    OPTS_Callback((tSndCallback)&cSSXAudio::HandleWind);
    SFX_End();
    mWindPlaying = 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", EndWind__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::EndWind()
{
    BANKMONITOR_DestroyAll((tSndCallback)&cSSXAudio::HandleWind);
    mWindVolume = 0.0f;
    mWindPlaying = 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HandleWind__9cSSXAudioP20cBankMonitorInstancef);
#ifdef SKIP_ASM
void cSSXAudio::HandleWind(cBankMonitorInstance*, float)
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PlayThunder__9cSSXAudiof);
#ifdef SKIP_ASM
// It always comes at once: nothing reads the delay.
void cSSXAudio::PlayThunder(float)
{
    if (!IsSoundOver(mThunderHandle)) {
        BANKMONITOR_StopHandle(mThunderHandle, MONITOR_BANK, 0.0f);
    }
    SFX_Begin(kBANK_Track0, 16);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    mThunderHandle = SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", Surface__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// What the board sounds like on the ground, or the rail, under the rider.
int cSSXAudio::Surface(cRider* rider)
{
    int surfaceType;
    if (rider->getMotionState() == MS_Railslide) {
        surfaceType = mRailType;
    } else {
        surfaceType = rider->getSurfaceType();
    }
    switch (surfaceType) {
    case eST_Snow_Powder:
    case eST_Snow_DeepPowder:
    case eST_Impassable:
        return kBoardSound_Powder;
    case eST_Snow_Loose:
        return kBoardSound_Loose;
    case eST_Ice_Surface:
        return kBoardSound_Ice;
    case eST_Rock_Surface:
    case eST_Gravel_Surface:
    case eST_Rock_WipeOut:
        return kBoardSound_Rock;
    case eST_Wood_Surface:
        return kBoardSound_Wood;
    case eST_Metal_Surface:
        return kBoardSound_Metal;
    case eST_Glass_Surface:
        return kBoardSound_Glass;
    case eST_Undefined:
    case eST_Snow_Packed:
    case eST_Water_Surface:
    case eST_Slush_Surface:
    case eST_Sand_Surface:
    case eST_BlackIce:
    case eST_Grass:
    case eST_Pavement:
    case eST_Concrete:
    case eST_Num:
        return kBoardSound_Packed;
    }
    return kBoardSound_Packed;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", GetBoardBank__9cSSXAudioi);
#ifdef SKIP_ASM
int cSSXAudio::GetBoardBank(int surface)
{
    if (surface > kBoardSound_Ice) {
        return kBANK_Board;
    }
    return kBANK_SpuBoard;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BeginChatter__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The board's rattle on hard ground. All three board loops start silent; their callbacks set volume and pitch each
// frame.
void cSSXAudio::BeginChatter(cRider* rider)
{
    if (!rider->isLocalHuman()) {
        return;
    }
    int splitScreen = 0;
    CheckSplitScreen(this, splitScreen);
    SFX_Begin(GetBoardBank(kBoardSound_Packed), 0);
    OPTS_Vol(0);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_Board, 0));
    OPTS_Position(&rider->mPosition);
    OPTS_Callback((tSndCallback)&cSSXAudio::HandleChatter);
    OPTS_Ptr(rider);
    OPTS_Viewport(GetClosestCamera(rider));
    OPTS_Radius(BOARD_RADIUS, -1.0f);
    OPTS_CloseOnEnd(false);
    if (splitScreen) {
        OPTS_TwoPlayerPan(true);
        OPTS_TwoPlayerSide(rider->getViewIndex());
    }
    SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BeginGlide__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
// The board running straight over a surface.
void cSSXAudio::BeginGlide(cRider* rider, int surface)
{
    if (rider->isLocalHuman()) {
        int splitScreen = 0;
        CheckSplitScreen(this, splitScreen);
        SFX_Begin(GetBoardBank(surface), surface * kBoardPatch_PerSurface + kBoardPatch_Glide);
        OPTS_Vol(0);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_Board, 0));
        OPTS_Position(&rider->mPosition);
        OPTS_Callback((tSndCallback)&cSSXAudio::HandleGlide);
        OPTS_Ptr(rider);
        OPTS_Viewport(GetClosestCamera(rider));
        OPTS_CloseOnEnd(false);
        OPTS_Radius(BOARD_RADIUS, -1.0f);
        if (splitScreen) {
            OPTS_TwoPlayerPan(true);
            OPTS_TwoPlayerSide(rider->getViewIndex());
        }
        SFX_End();
    } else {
        SFX_Begin(GetBoardBank(surface), surface * kBoardPatch_PerSurface + kBoardPatch_AIGlide);
        OPTS_Vol(0);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_Board, 0));
        OPTS_Position(&rider->mPosition);
        OPTS_Callback((tSndCallback)&cSSXAudio::HandleAIGlide);
        OPTS_CloseOnEnd(false);
        OPTS_Ptr(rider);
        OPTS_Radius(BOARD_RADIUS, -1.0f);
        SFX_End();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BeginCarve__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
// The board's edge cutting in.
void cSSXAudio::BeginCarve(cRider* rider, int surface)
{
    if (!rider->isLocalHuman()) {
        return;
    }
    int splitScreen = 0;
    CheckSplitScreen(this, splitScreen);
    SFX_Begin(GetBoardBank(surface), surface * kBoardPatch_PerSurface + kBoardPatch_Carve);
    OPTS_Vol(0);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_Board, 0));
    OPTS_Position(&rider->mPosition);
    OPTS_Callback((tSndCallback)&cSSXAudio::HandleCarve);
    OPTS_CloseOnEnd(false);
    OPTS_Ptr(rider);
    OPTS_Viewport(GetClosestCamera(rider));
    OPTS_Radius(BOARD_RADIUS, -1.0f);
    if (splitScreen) {
        OPTS_TwoPlayerPan(true);
        OPTS_TwoPlayerSide(rider->getViewIndex());
    }
    SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BeginAllRiderSound__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::BeginAllRiderSound()
{
    StopAllRiderSounds();
    for (int i = 0; i < cAudioInterface::getAI()->getNumRiders(); i++) {
        BeginRiderSound(cAudioInterface::getAI()->getRider(i));
    }
    mWindVolume = 0.0f;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BeginRiderSound__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::BeginRiderSound(cRider* rider)
{
    int motion = rider->getMotionState();
    int surface = Surface(rider);
    rider->LastMotionType[0] = motion;
    rider->LastMotionType[1] = motion;
    rider->LastSnowType[0] = surface;
    rider->LastSnowType[1] = surface;
    BeginChatter(rider);
    BeginGlide(rider, surface);
    BeginCarve(rider, surface);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", StopRiderSound__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::StopRiderSound(cRider* rider)
{
    BANKMONITOR_DestroyAllWithPtr(rider);
    MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::TurboUseCheck);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", StopAllRiderSounds__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::StopAllRiderSounds()
{
    EndWind();
    BANKMONITOR_DestroyAll((tSndCallback)&cSSXAudio::HandleChatter);
    BANKMONITOR_DestroyAll((tSndCallback)&cSSXAudio::HandleGlide);
    BANKMONITOR_DestroyAll((tSndCallback)&cSSXAudio::HandleAIGlide);
    BANKMONITOR_DestroyAll((tSndCallback)&cSSXAudio::HandleCarve);
    MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::TurboUseCheck);
    if (mTurboRef > 0) {
        BANKMONITOR_StopHandle(mTurboHandle, MONITOR_BANK, 0.0f);
        mTurboRef = 0;
    }
    BANKMONITOR_DestroyAll((tSndCallback)&cSSXAudio::HandleWipeoutSlide);
    BANKMONITOR_DestroyAll((tSndCallback)&cSSXAudio::HandleWipeoutTumble);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HandleChatter__9cSSXAudioP20cBankMonitorInstancef);
#ifdef SKIP_ASM
void cSSXAudio::HandleChatter(cBankMonitorInstance* sound, float)
{
    int volume;
    int bend;
    cRider* rider = (cRider*)sound->mPtr;
    bend = 0x40;
    volume = 0;
    if (rider->getMotionState() == MS_Ground) {
        ChatterProgram(rider, volume, bend);
    }
    if (rider->getMotionState() == MS_Wipeout) {
        volume = 0;
    }
    if (rider->isPastFinishLine()) {
        volume = 0;
    }
    if (IsPaused()) {
        volume = 0;
    }
    sound->mBaseVol = volume;
    sound->PitchUpdate(bend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HandleGlide__9cSSXAudioP20cBankMonitorInstancef);
#ifdef SKIP_ASM
// A new surface needs another sample: the loop is ended and a new one started.
void cSSXAudio::HandleGlide(cBankMonitorInstance* sound, float)
{
    int volume;
    int bend;
    cRider* rider = (cRider*)sound->mPtr;
    int motion = rider->getMotionState();
    if (motion != rider->LastMotionType[0]) {
        rider->LastMotionType[0] = motion;
    }
    volume = 0;
    bend = 0x40;
    if (motion == MS_Air || motion == MS_Handplant) {
        if (GetSurfaceProgramType(rider->LastSnowType[0], rider) == keSurfaceProgram_Rail) {
            rider->LastSnowType[0] = kBoardSound_LeftRail;
        }
    } else {
        int surface = Surface(rider);
        if (surface != rider->LastSnowType[0]) {
            rider->LastSnowType[0] = surface;
            sound->Reset();
            BeginGlide(rider, surface);
        } else {
            GlideProgram(Surface(rider), rider, volume, bend);
        }
    }
    if (rider->getMotionState() == MS_Wipeout) {
        volume = 0;
    }
    if (IsPaused()) {
        volume = 0;
    }
    sound->mBaseVol = volume;
    sound->PitchUpdate(bend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HandleAIGlide__9cSSXAudioP20cBankMonitorInstancef);
#ifdef SKIP_ASM
void cSSXAudio::HandleAIGlide(cBankMonitorInstance* sound, float)
{
    int volume;
    int bend;
    cRider* rider = (cRider*)sound->mPtr;
    int motion = rider->getMotionState();
    if (motion != rider->LastMotionType[0]) {
        rider->LastMotionType[0] = motion;
    }
    volume = 0;
    bend = 0x40;
    if (motion == MS_Ground || motion == MS_Railslide) {
        int surface = Surface(rider);
        if (surface != rider->LastSnowType[0]) {
            rider->LastSnowType[0] = surface;
            sound->Reset();
            BeginGlide(rider, Surface(rider));
        }
        AIGlideProgram(Surface(rider), rider, volume, bend);
    }
    if (IsPaused()) {
        volume = 0;
    }
    sound->mBaseVol = volume;
    sound->PitchUpdate(bend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HandleCarve__9cSSXAudioP20cBankMonitorInstancef);
#ifdef SKIP_ASM
// As HandleGlide, for the edge's loop.
void cSSXAudio::HandleCarve(cBankMonitorInstance* sound, float)
{
    int volume;
    int bend;
    cRider* rider = (cRider*)sound->mPtr;
    bend = 0x40;
    volume = 0;
    int motion = rider->getMotionState();
    if (motion == MS_Air || motion == MS_Handplant) {
        if (GetSurfaceProgramType(rider->LastSnowType[1], rider) == keSurfaceProgram_Rail) {
            rider->LastSnowType[1] = kBoardSound_LeftRail;
        }
    } else {
        int surface = Surface(rider);
        if (surface != rider->LastSnowType[1]) {
            rider->LastSnowType[1] = surface;
            sound->Reset();
            BeginCarve(rider, Surface(rider));
        } else {
            CarveProgram(Surface(rider), rider, volume, bend);
        }
    }
    if (rider->getMotionState() == MS_Wipeout) {
        volume = 0;
    }
    if (IsPaused()) {
        volume = 0;
    }
    sound->mBaseVol = volume;
    sound->PitchUpdate(bend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", ChatterProgram__9cSSXAudioP6cRiderRiT2);
#ifdef SKIP_ASM
void cSSXAudio::ChatterProgram(cRider* rider, int& volume, int& bend)
{
    float speed = rider->mAudioSpeed;
    AudioTable volumeCurve = chatterVolumeCurve;
    AudioTable bendCurve = chatterBendCurve;
    volume = (int)volumeCurve.evaluate(speed);
    bend = (int)(bendCurve.evaluate(speed) * kNoBend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", GlideProgram__9cSSXAudioiP6cRiderRiT3);
#ifdef SKIP_ASM
void cSSXAudio::GlideProgram(int surface, cRider* rider, int& volume, int& bend)
{
    volume = 0;
    bend = kNoBend;
    int programType = GetSurfaceProgramType(surface, rider);
    if (programType == keSurfaceProgram_Hard) {
        HardGlideProgram(rider, volume, bend);
    } else if (programType == keSurfaceProgram_Soft) {
        SoftGlideProgram(rider, volume, bend);
    } else if (programType == keSurfaceProgram_Rail) {
        RailGlideProgram(rider, volume, bend);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", AIGlideProgram__9cSSXAudioiP6cRiderRiT3);
#ifdef SKIP_ASM
void cSSXAudio::AIGlideProgram(int surface, cRider* rider, int& volume, int& bend)
{
    volume = 0;
    bend = kNoBend;
    int programType = GetSurfaceProgramType(surface, rider);
    if (programType == keSurfaceProgram_Hard) {
        AIHardGlideProgram(rider, volume, bend);
    } else if (programType == keSurfaceProgram_Soft) {
        AISoftGlideProgram(rider, volume, bend);
    } else if (programType == keSurfaceProgram_Rail) {
        AIRailGlideProgram(rider, volume, bend);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", CarveProgram__9cSSXAudioiP6cRiderRiT3);
#ifdef SKIP_ASM
void cSSXAudio::CarveProgram(int surface, cRider* rider, int& volume, int& bend)
{
    volume = 0;
    bend = kNoBend;
    int programType = GetSurfaceProgramType(surface, rider);
    if (programType == keSurfaceProgram_Hard) {
        HardCarveProgram(rider, volume, bend);
    } else if (programType == keSurfaceProgram_Soft) {
        SoftCarveProgram(rider, volume, bend);
    } else if (programType == keSurfaceProgram_Rail) {
        RailCarveProgram(rider, volume, bend);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", GetSurfaceProgramType__9cSSXAudioiP6cRider);
#ifdef SKIP_ASM
int cSSXAudio::GetSurfaceProgramType(int surface, cRider* rider)
{
    int programType;
    switch (surface) {
    case kBoardSound_Ice:
        programType = rider->getMotionState() == MS_Railslide ? keSurfaceProgram_Rail : keSurfaceProgram_Hard;
        break;
    case kBoardSound_Powder:
    case kBoardSound_Loose:
        programType = keSurfaceProgram_Soft;
        break;
    case kBoardSound_Metal:
    case kBoardSound_Wood:
    case 6:
    case kBoardSound_Rock:
    case kBoardSound_Glass:
        programType = keSurfaceProgram_Rail;
        break;
    case kBoardSound_Packed:
    default:
        programType = keSurfaceProgram_Hard;
        break;
    }
    return programType;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HardGlideProgram__9cSSXAudioP6cRiderRiT2);
#ifdef SKIP_ASM
// The glide is loud when the rider presses down and neither carves nor brakes. A jump in the level is slewed.
void cSSXAudio::HardGlideProgram(cRider* rider, int& volume, int& bend)
{
    float level = rider->mAudioPressure;
    level *= 1.0f - (rider->mAudioEdging + rider->mAudioBraking);
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        level = level * speed * 10.0f;
    }
    int idx = rider->getAIIndex();
    float last = mLastGlide[idx];
    float drop = last - level;
    if (__builtin_fabsf(drop) > 0.1f) {
        if (level < last) {
            level = last - drop * 0.25f;
        } else if (last < level) {
            level = last + (level - last) * 0.25f;
        }
    }
    AudioTable volumeCurve = hardGlideVolumeCurve;
    mLastGlide[idx] = level;
    AudioTable bendCurve = hardGlideBendCurve;
    volume = (int)volumeCurve.evaluate(level);
    bend = (int)(bendCurve.evaluate(level) * kNoBend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", SoftGlideProgram__9cSSXAudioP6cRiderRiT2);
#ifdef SKIP_ASM
void cSSXAudio::SoftGlideProgram(cRider* rider, int& volume, int& bend)
{
    float level = rider->mAudioPressure;
    level *= 1.0f - (rider->mAudioEdging + rider->mAudioBraking);
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        level = level * speed * 10.0f;
    }
    int idx = rider->getAIIndex();
    float last = mLastGlide[idx];
    float drop = last - level;
    if (__builtin_fabsf(drop) > 0.1f) {
        if (level < last) {
            level = last - drop * 0.25f;
        } else if (last < level) {
            level = last + (level - last) * 0.25f;
        }
    }
    AudioTable volumeCurve = softGlideVolumeCurve;
    mLastGlide[idx] = level;
    AudioTable bendCurve = softGlideBendCurve;
    volume = (int)volumeCurve.evaluate(level);
    bend = (int)(bendCurve.evaluate(level) * kNoBend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", RailGlideProgram__9cSSXAudioP6cRiderRiT2);
#ifdef SKIP_ASM
void cSSXAudio::RailGlideProgram(cRider* rider, int& volume, int& bend)
{
    float level = rider->mAudioPressure;
    level *= 1.0f - (rider->mAudioEdging + rider->mAudioBraking);
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        level = level * speed * 10.0f;
    }
    int idx = rider->getAIIndex();
    float last = mLastGlide[idx];
    float drop = last - level;
    if (__builtin_fabsf(drop) > 0.1f) {
        if (level < last) {
            level = last - drop * 0.25f;
        } else if (last < level) {
            level = last + (level - last) * 0.25f;
        }
    }
    AudioTable volumeCurve = railGlideVolumeCurve;
    mLastGlide[idx] = level;
    AudioTable bendCurve = railGlideBendCurve;
    volume = (int)volumeCurve.evaluate(level);
    bend = (int)(bendCurve.evaluate(level) * kNoBend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", AIHardGlideProgram__9cSSXAudioP6cRiderRiT2);
#ifdef SKIP_ASM
void cSSXAudio::AIHardGlideProgram(cRider* rider, int& volume, int& bend)
{
    HardGlideProgram(rider, volume, bend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", AISoftGlideProgram__9cSSXAudioP6cRiderRiT2);
#ifdef SKIP_ASM
void cSSXAudio::AISoftGlideProgram(cRider* rider, int& volume, int& bend)
{
    SoftGlideProgram(rider, volume, bend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", AIRailGlideProgram__9cSSXAudioP6cRiderRiT2);
#ifdef SKIP_ASM
void cSSXAudio::AIRailGlideProgram(cRider* rider, int& volume, int& bend)
{
    RailGlideProgram(rider, volume, bend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HardCarveProgram__9cSSXAudioP6cRiderRiT2);
#ifdef SKIP_ASM
// The carve is as loud as the rider edges or brakes, and the pressure bends its pitch. It comes up slower than it
// fades.
void cSSXAudio::HardCarveProgram(cRider* rider, int& volume, int& bend)
{
    float pressure = rider->mAudioPressure;
    float level = rider->mAudioEdging + rider->mAudioBraking;
    int idx = rider->getAIIndex();
    float last = mLastCarveEdging[idx];
    float drop = last - level;
    if (__builtin_fabsf(drop) > 0.1f) {
        if (level < last) {
            level = last - drop * 0.5f;
        } else if (last < level) {
            level = last + (level - last) * 0.125f;
        }
    }
    AudioTable volumeCurve = hardCarveVolumeCurve;
    mLastCarveEdging[idx] = level;
    AudioTable bendCurve = hardCarveBendCurve;
    volume = (int)volumeCurve.evaluate(level);
    bend = (int)(bendCurve.evaluate(pressure) * kNoBend);
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        volume = (int)((float)volume * speed * 10.0f);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", SoftCarveProgram__9cSSXAudioP6cRiderRiT2);
#ifdef SKIP_ASM
void cSSXAudio::SoftCarveProgram(cRider* rider, int& volume, int& bend)
{
    float level = rider->mAudioEdging + rider->mAudioBraking;
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        level = level * speed * 10.0f;
    }
    float pressure = rider->mAudioPressure;
    int idx = rider->getAIIndex();
    float last = mLastCarveEdging[idx];
    float drop = last - level;
    if (__builtin_fabsf(drop) > 0.1f) {
        if (level < last) {
            level = last - drop * 0.5f;
        } else if (last < level) {
            level = last + (level - last) * 0.125f;
        }
    }
    AudioTable volumeCurve = softCarveVolumeCurve;
    mLastCarveEdging[idx] = level;
    AudioTable bendCurve = softCarveBendCurve;
    volume = (int)volumeCurve.evaluate(level);
    bend = (int)(bendCurve.evaluate(pressure) * kNoBend);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", RailCarveProgram__9cSSXAudioP6cRiderRiT2);
#ifdef SKIP_ASM
// On a rail the carve is always at full volume. The level is still kept, for the surface after the rail.
void cSSXAudio::RailCarveProgram(cRider* rider, int& volume, int& bend)
{
    float pressure = rider->mAudioPressure;
    float level = rider->mAudioEdging + rider->mAudioBraking;
    int idx = rider->getAIIndex();
    float last = mLastCarveEdging[idx];
    float drop = last - level;
    if (__builtin_fabsf(drop) > 0.1f) {
        if (level < last) {
            level = last - drop * 0.5f;
        } else if (last < level) {
            level = last + (level - last) * 0.125f;
        }
    }
    mLastCarveEdging[idx] = level;
    volume = 127;
    AudioTable bendCurve = railCarveBendCurve;
    bend = (int)(bendCurve.evaluate(pressure) * kNoBend);
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        volume = (int)((float)volume * speed * 10.0f);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", Lift__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
static inline int ClampLiftVolume(int volume, int low, int high)
{
    bool belowHigh = volume < high;
    if (belowHigh && volume < low) {
        return low;
    }
    if (belowHigh) {
        return volume;
    }
    FM_BARRIER(); // FAKEMATCH: without it the second test of belowHigh becomes a conditional move
    return high;
}

// The board leaves the ground.
void cSSXAudio::Lift(cRider* rider)
{
    int view = -1;
    if (ReplayMode()) {
        view = 0;
    } else if (rider->isLocalHuman()) {
        view = rider->getViewIndex();
    }
    if (GetFocusRider(view) == rider) {
        int volume = ClampLiftVolume((int)(rider->mAudioSpeed * 127.0f), 64, 127);
        if (!IsSoundOver(mCharLiftHandle)) {
            BANKMONITOR_StopHandle(mCharLiftHandle, MONITOR_BANK, 0.0f);
        }
        int splitScreen = 0;
        if (rider->isLocalHuman()) {
            CheckSplitScreen(this, splitScreen);
        }
        SFX_Begin(kBANK_Land, Surface(rider) * kBoardPatch_PerSurface + kBoardPatch_Lift);
        OPTS_Vol(volume);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_Board, 0));
        OPTS_Position(&rider->mPosition);
        OPTS_Viewport(GetClosestCamera(rider));
        if (splitScreen) {
            OPTS_TwoPlayerPan(true);
            OPTS_TwoPlayerSide(rider->getViewIndex());
        }
        mCharLiftHandle = SFX_End();
    }
    LiftWithAirTime(rider);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", LiftWithAirTime__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// What depends on how long the jump will be. The prediction takes a few frames: until it is done, UpdateLift tries
// again.
void cSSXAudio::LiftWithAirTime(cRider* rider)
{
    if (!rider->mAirPredictor->isSimDone()) {
        SetNeedLift(rider->getAIIndex(), true);
        return;
    }
    int view = -1;
    SetNeedLift(rider->getAIIndex(), false);
    float airTime = rider->mAirPredictor->TotalAirTime;
    SpeakBigAir(rider);
    if (ReplayMode()) {
        view = 0;
    } else if (rider->isLocalHuman()) {
        view = rider->getViewIndex();
    }
    if (GetFocusRider(view) == rider && airTime > 2.0f) {
        RequestAnticipation(view);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", UpdateLift__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::UpdateLift()
{
    for (int i = 0; i < 6; i++) {
        if (mNeedLift[i] && i < cAudioInterface::getAI()->getNumRiders()) {
            cRider* rider = cAudioInterface::getAI()->getRider(i);
            if (rider != 0) {
                LiftWithAirTime(rider);
                continue;
            }
        }
        mNeedLift[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", GetNeedLift__9cSSXAudioi);
#ifdef SKIP_ASM
int cSSXAudio::GetNeedLift(int i)
{
    if (i < 6) {
        return mNeedLift[i];
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", SetNeedLift__9cSSXAudioib);
#ifdef SKIP_ASM
void cSSXAudio::SetNeedLift(int i, bool needLift)
{
    if (i < 6) {
        mNeedLift[i] = needLift;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", ResetLift__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::ResetLift()
{
    for (int i = 0; i < 6; i++) {
        mNeedLift[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", Land__9cSSXAudioP6cRiderf);
#ifdef SKIP_ASM
// The landing's thump, and the crowd's cheer for the power the landed trick earned.
void cSSXAudio::Land(cRider* rider, float powerupGained)
{
    int view = -1;
    if (ReplayMode()) {
        view = 0;
    } else if (rider->isLocalHuman()) {
        view = rider->getViewIndex();
    }
    if (GetFocusRider(view) == rider) {
        if (powerupGained <= 0.0f) {
            CancelAnticipation(view);
        } else if (powerupGained < 0.25f) {
            PlayTrickCheer(0, view);
        } else if (powerupGained < 0.65f) {
            PlayTrickCheer(1, view);
        } else {
            PlayTrickCheer(2, view);
        }
    }
    if (rider->isComputer() || !rider->isLocal()) {
        if (CameraInRange(*rider->getPosition(), BOARD_RADIUS) < 0) {
            return;
        }
    }
    AudioTable landCurve = landVolumeCurve;
    int volume = (int)landCurve.evaluate(rider->LastLandSpeed);
    if (volume > 127) {
        volume = 127;
    }
    if (volume < 0) {
        volume = 0;
    }
    int patch;
    if (rider->isLocalHuman()) {
        patch = Surface(rider) * kBoardPatch_PerSurface + kBoardPatch_Land;
    } else {
        patch = Surface(rider) * kBoardPatch_PerSurface + kBoardPatch_AILand;
    }
    if (!IsSoundOver(mCharLandHandle)) {
        BANKMONITOR_StopHandle(mCharLandHandle, MONITOR_BANK, 0.0f);
    }
    int splitScreen = 0;
    if (rider->isLocalHuman()) {
        CheckSplitScreen(this, splitScreen);
    }
    int bank = kBANK_Land;
    SFX_Begin(bank, patch);
    OPTS_Vol(volume);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_Board, 0));
    OPTS_Radius(LAND_RADIUS, -1.0f);
    OPTS_Position(&rider->mPosition);
    OPTS_Viewport(GetClosestCamera(rider));
    if (splitScreen) {
        OPTS_TwoPlayerPan(true);
        OPTS_TwoPlayerSide(rider->getViewIndex());
    }
    mCharLandHandle = SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PlayPauseSound__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::PlayPauseSound()
{
    return SFX_Play2D(kBANK_Main, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", MenuSound__9cSSXAudio14eMenuSoundType);
#ifdef SKIP_ASM
void cSSXAudio::MenuSound(eMenuSoundType cue)
{
    int patch = kNoMenuSoundID;
    switch (cue) {
    case keMenuSoundType_FEScrollText:
    case keMenuSoundType_FESelectText:
        patch = kNoMenuSoundID;
        break;
    case keMenuSoundType_FEChallenge:
        patch = 16;
        break;
    case keMenuSoundType_FEMail:
        patch = 17;
        break;
    case keMenuSoundType_FEForward:
    case keMenuSoundType_IGForward:
        patch = 3;
        break;
    case keMenuSoundType_FEBack:
    case keMenuSoundType_IGBack:
        patch = 4;
        break;
    case keMenuSoundType_FELeftRight:
    case keMenuSoundType_IGLeftRight:
        patch = 2;
        break;
    case keMenuSoundType_FEUpDown:
    case keMenuSoundType_IGUpDown:
        patch = 1;
        break;
    case keMenuSoundType_FEError:
    case keMenuSoundType_IGError:
        patch = 13;
        break;
    case keMenuSoundType_IGOverlayPopup:
        patch = 18;
        break;
    case keMenuSoundType_SnowSwoosh:
        patch = 7;
        break;
    }
    if (patch != kNoMenuSoundID) {
        SFX_Play2D(kBANK_Main, patch);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PlayHistoryExists__9cSSXAudioii);
#ifdef SKIP_ASM
// The play history keeps a sound from being started again too soon. A record is five numbers: what caused the sound (an
// ePlayEvent, or the instance's address), its handle (0: none), the monitor's clock when it lapses, whether it loops,
// and the part of the instance that was hit.
bool cSSXAudio::PlayHistoryExists(int Ptr, int Hull)
{
    int n = mPlayHistory.Used();
    for (int i = 0; i < n; i += 5) {
        int ptr = mPlayHistory.Peek(i);
        int hull = mPlayHistory.Peek(i + 4);
        if (Ptr == ptr && Hull == hull) {
            int handle = mPlayHistory.Peek(i + 1);
            if (handle != 0 && BANKMONITOR_GetHandle(handle, MONITOR_BANK) == 0) {
                continue;
            }
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PlayHistoryUpdate__9cSSXAudio);
#ifdef SKIP_ASM
// Drops the records that have lapsed, and stops their loops.
void cSSXAudio::PlayHistoryUpdate()
{
    int n = mPlayHistory.Used() / 5;
    for (int i = 0; i < n; i++) {
        int ptr = mPlayHistory.Pop();
        int handle = mPlayHistory.Pop();
        int time = mPlayHistory.Pop();
        int looping = mPlayHistory.Pop();
        int hull = mPlayHistory.Pop();
        if (handle < 0) {
            continue;
        }
        if (handle != 0 && BANKMONITOR_GetHandle(handle, MONITOR_BANK) == 0) {
            continue;
        }
        if (MONITOR_Counter() < time) {
            mPlayHistory.Push(ptr);
            mPlayHistory.Push(handle);
            mPlayHistory.Push(time);
            mPlayHistory.Push(looping);
            mPlayHistory.Push(hull);
        } else if (time == kPlayHistoryNoTimeout) {
            mPlayHistory.Push(ptr);
            mPlayHistory.Push(handle);
            mPlayHistory.Push(time);
            mPlayHistory.Push(looping);
            mPlayHistory.Push(hull);
        } else if (looping != 0) {
            BANKMONITOR_StopHandle(handle, MONITOR_BANK, 0.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayHistoryAdd);
#ifdef SKIP_ASM
// A full history loses its oldest record, and that sound stops.
void cSSXAudio::PlayHistoryAdd(int Ptr, int Handle, int Time, int Looping, int Hull)
{
    if (mPlayHistory.Full()) {
        mPlayHistory.Pop();
        BANKMONITOR_StopHandle(mPlayHistory.Pop(), MONITOR_BANK, 0.0f);
        mPlayHistory.Pop();
        mPlayHistory.Pop();
        mPlayHistory.Pop();
    }
    mPlayHistory.Push(Ptr);
    mPlayHistory.Push(Handle);
    mPlayHistory.Push(Time);
    mPlayHistory.Push(Looping);
    mPlayHistory.Push(Hull);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PlayHistoryUpdateTime__9cSSXAudioiii);
#ifdef SKIP_ASM
// Retail counts numbers here, not records, so the history goes round five times. It ends up the same.
void cSSXAudio::PlayHistoryUpdateTime(int SearchPtr, int NewTime, int SearchHull)
{
    int n = mPlayHistory.Used();
    for (int i = 0; i < n; i++) {
        int ptr = mPlayHistory.Pop();
        int handle = mPlayHistory.Pop();
        int time = mPlayHistory.Pop();
        int looping = mPlayHistory.Pop();
        int hull = mPlayHistory.Pop();
        if (SearchPtr == ptr && SearchHull == hull) {
            time = NewTime;
        }
        mPlayHistory.Push(ptr);
        mPlayHistory.Push(handle);
        mPlayHistory.Push(time);
        mPlayHistory.Push(looping);
        mPlayHistory.Push(hull);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PlayHistoryTimeout__9cSSXAudioi);
#ifdef SKIP_ASM
// Forgets every sound of one cause and stops its loops. (Five times round, as PlayHistoryUpdateTime.) Nothing calls it.
void cSSXAudio::PlayHistoryTimeout(int SearchPtr)
{
    int n = mPlayHistory.Used();
    for (int i = 0; i < n; i++) {
        int ptr = mPlayHistory.Pop();
        int handle = mPlayHistory.Pop();
        int time = mPlayHistory.Pop();
        int looping = mPlayHistory.Pop();
        int hull = mPlayHistory.Pop();
        if (SearchPtr == ptr) {
            if (looping != 0) {
                BANKMONITOR_StopHandle(handle, MONITOR_BANK, 0.0f);
            }
        } else {
            mPlayHistory.Push(ptr);
            mPlayHistory.Push(handle);
            mPlayHistory.Push(time);
            mPlayHistory.Push(looping);
            mPlayHistory.Push(hull);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_CollisionSound);
#ifdef SKIP_ASM
// The sound of an object a rider hits, louder the faster the rider is. `hull` is the part of it that was hit; a part
// without a sound of its own has the first one's.
void cSSXAudio::CollisionSound(cRider* rider, tInstanceRecord* inst, int hull)
{
    if (inst->m_pInstanceAudio == 0) {
        return;
    }
    if (CameraInRange(*rider->getPosition(), BOARD_RADIUS) < 0) {
        return;
    }
    if (PlayHistoryExists((int)inst, hull)) {
        return;
    }
    int volume = (int)AudioTable::evaluateByIndex(0, Vec4Length(*rider->getVelocity()));
    if (volume > 127) {
        volume = 127;
    }
    if (volume < 0) {
        volume = 0;
    }
    tAudioData* audioData = inst->m_pInstanceAudio->mpAudioData;
    if (hull >= audioData->m_iNumCollisionTriggers) {
        hull = 0;
    }
    int* triggers = (int*)(audioData + 1);    // they follow the header
    int* trigger = triggers;
    if (triggers[hull] != 0) {
        trigger = &triggers[hull];
    }
    int handle = gWorldTriggerManager->HandleCollision((int)inst, *trigger, rider, volume);
    if (handle < 0) {
        return;
    }
    PlayHistoryAdd((int)inst, handle, MONITOR_Counter() + 1000, 0, hull);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", Wipeout__9cSSXAudioP6cRiderf);
#ifdef SKIP_ASM
// The crowd's reaction to a crash, by the boost it cost, and the music's dip.
void cSSXAudio::Wipeout(cRider* rider, float powerupLost)
{
    int view = -1;
    if (ReplayMode()) {
        view = 0;
    } else if (IS_LISTENER(rider)) {
        view = ViewOf(rider);
    }
    cRider* focus = GetFocusRider(view);
    PC_HOOK(snd_focus_rider, &focus);
    if (focus != rider) {
        return;
    }
    float lost = AbsF(powerupLost);
    if (lost <= 0.0f) {
        CancelAnticipation(view);
    } else if (lost < 0.25f) {
        PlayFallCheer(0, view);
    } else if (lost < 0.65f) {
        PlayFallCheer(1, view);
    } else {
        PlayFallCheer(2, view);
    }
    RestartMusicRamp(rider);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", WipeoutStart__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::WipeoutStart()
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", WipeoutHit__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The body hits the ground: snow has its own sound, anything else one of three (retail's random number can also give a
// fourth, the slide's).
void cSSXAudio::WipeoutHit(cRider* rider)
{
    if (rider->isComputer() || !rider->isLocal()) {
        if (CameraInRange(*rider->getPosition(), BOARD_RADIUS) < 0) {
            return;
        }
    }
    AudioTable volumeCurve = wipeoutVolumeCurve;
    int volume = (int)volumeCurve.evaluate(rider->LastLandSpeed);
    int bank = kBANK_Main;
    int patch;
    if (volume > 127) {
        volume = 127;
    }
    if (volume < 0) {
        volume = 0;
    }
    if (rider->getSurfaceType() == eST_Snow_Powder || rider->getSurfaceType() == eST_Snow_DeepPowder) {
        bank = kBANK_Land;
        patch = 9;
    } else {
        patch = ((unsigned int)SndRand() & 0x7FFF) * 3 / 0x7FFF + 48;
    }
    int splitScreen = 0;
    if (rider->isLocalHuman()) {
        CheckSplitScreen(this, splitScreen);
    }
    SFX_Begin(bank, patch);
    OPTS_Vol(volume);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    OPTS_Position(&rider->mPosition);
    OPTS_Viewport(GetClosestCamera(rider));
    if (splitScreen) {
        OPTS_TwoPlayerPan(true);
        OPTS_TwoPlayerSide(rider->getViewIndex());
    }
    SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", WipeoutSlideStart__9cSSXAudioP15cWipeoutControl);
#ifdef SKIP_ASM
// The body sliding over the snow, until WipeoutSlideEnd. HandleWipeoutSlide sets the volume.
void cSSXAudio::WipeoutSlideStart(cWipeoutControl* rider)
{
    if (rider->mWipeoutSlideHandle >= 0) {
        return;
    }
    if (rider->isComputer() || !rider->isLocal()) {
        if (CameraInRange(*rider->getPosition(), BOARD_RADIUS) < 0) {
            return;
        }
    }
    AudioTable volumeCurve = wipeoutVolumeCurve;
    int volume = (int)volumeCurve.evaluate(rider->LastLandSpeed);
    int patch = 51;
    if (volume > 127) {
        volume = 127;
    }
    if (volume < 0) {
        volume = 0;
    }
    int splitScreen = 0;
    if (rider->isLocalHuman()) {
        CheckSplitScreen(this, splitScreen);
    }
    SFX_Begin(kBANK_Main, patch);
    OPTS_Vol(volume);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    OPTS_Position(&rider->mPosition);
    OPTS_Viewport(GetClosestCamera(rider));
    OPTS_Ptr(rider);
    OPTS_Callback((tSndCallback)&cSSXAudio::HandleWipeoutSlide);
    OPTS_CloseOnEnd(false);
    if (splitScreen) {
        OPTS_TwoPlayerPan(true);
        OPTS_TwoPlayerSide(rider->getViewIndex());
    }
    rider->mWipeoutSlideHandle = SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HandleWipeoutSlide__9cSSXAudioP20cBankMonitorInstancef);
#ifdef SKIP_ASM
void cSSXAudio::HandleWipeoutSlide(cBankMonitorInstance*, float)
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", WipeoutSlideEnd__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::WipeoutSlideEnd(cRider* rider)
{
    if (rider->mWipeoutSlideHandle >= 0) {
        cAudioInterface::bxAudio()->BANKMONITOR_StopHandle(rider->mWipeoutSlideHandle, MONITOR_BANK, 0.75f);
        rider->mWipeoutSlideHandle = -1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", WipeoutTumbleStart__9cSSXAudioP15cWipeoutControl);
#ifdef SKIP_ASM
// The body tumbling, until WipeoutTumbleEnd. HandleWipeoutTumble sets the volume.
void cSSXAudio::WipeoutTumbleStart(cWipeoutControl* rider)
{
    if (rider->mWipeoutTumbleHandle >= 0) {
        return;
    }
    if (rider->isComputer() || !rider->isLocal()) {
        if (CameraInRange(*rider->getPosition(), BOARD_RADIUS) < 0) {
            return;
        }
    }
    AudioTable volumeCurve = wipeoutVolumeCurve;
    int volume = (int)volumeCurve.evaluate(rider->LastLandSpeed);
    int patch = 52;
    if (volume > 127) {
        volume = 127;
    }
    if (volume < 0) {
        volume = 0;
    }
    int splitScreen = 0;
    if (rider->isLocalHuman()) {
        CheckSplitScreen(this, splitScreen);
    }
    SFX_Begin(kBANK_Main, patch);
    OPTS_Vol(volume);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    OPTS_Position(&rider->mPosition);
    OPTS_Viewport(GetClosestCamera(rider));
    OPTS_Ptr(rider);
    OPTS_Callback((tSndCallback)&cSSXAudio::HandleWipeoutTumble);
    OPTS_CloseOnEnd(false);
    if (splitScreen) {
        OPTS_TwoPlayerPan(true);
        OPTS_TwoPlayerSide(rider->getViewIndex());
    }
    rider->mWipeoutTumbleHandle = SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HandleWipeoutTumble__9cSSXAudioP20cBankMonitorInstancef);
#ifdef SKIP_ASM
void cSSXAudio::HandleWipeoutTumble(cBankMonitorInstance*, float)
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", WipeoutTumbleEnd__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::WipeoutTumbleEnd(cRider* rider)
{
    if (rider->mWipeoutTumbleHandle >= 0) {
        cAudioInterface::bxAudio()->BANKMONITOR_StopHandle(rider->mWipeoutTumbleHandle, MONITOR_BANK, 0.75f);
        rider->mWipeoutTumbleHandle = -1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", WipeoutEnd__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::WipeoutEnd()
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", WorldSound__9cSSXAudioP15tInstanceRecordi);
#ifdef SKIP_ASM
// Plays one of the world's sounds once, at an object. The sound's number says its bank: up to 99 the mountain's, then
// 50 numbers for each of the two track banks, and the transport's from 200.
void cSSXAudio::WorldSound(tInstanceRecord* inst, int sound)
{
    // PC: an imported track's world sounds are its source game's (pc/tracks/sounds.cpp)
    if (PC_HOOK_HANDLED(track_world_sound, this, inst, sound)) {
        return;
    }
    if (sound == 0) {
        return;
    }
    if (sound == 102 && NewRace()->getLocation()->locationID == kLOCATION_ARA1) {
        return;
    }
    if (mLoadingLoopHandle >= 0) {
        return;
    }
    if (PlayHistoryExists((int)inst, 0)) {
        return;
    }
    int maxVolume = 80;
    t4Vector pos = *(t4Vector*)inst->m_fmTransform.m[3];
    int bank = kBANK_Mountain;
    int patch;
    if (sound < 100) {
        patch = sound;
    } else if (sound < 150) {
        patch = sound - 100;
        bank = kBANK_Track0;
    } else if (sound < 200) {
        patch = sound - 150;
        bank = kBANK_Track1;
    } else {
        patch = sound - 200;
        bank = kBANK_Transport;
    }
    SFX_Begin(bank, patch);
    OPTS_Vol(127);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    OPTS_Position(&pos);
    OPTS_StaticPos();
    OPTS_Radius(WORLD_RADIUS, -1.0f);
    OPTS_Viewport(GetClosestCamera(&pos));
    OPTS_MapToMaxVol(maxVolume);
    int handle = SFX_End();
    PlayHistoryAdd((int)inst, handle, MONITOR_Counter() + 50, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", AttachSound__9cSSXAudioP15tInstanceRecordii);
#ifdef SKIP_ASM
// Plays one of the world's sounds (see WorldSound) for as long as an object is there, and moves it along with one
// mesh of the object or, for kModelMesh, with the whole.
void cSSXAudio::AttachSound(tInstanceRecord* inst, int sound, int mesh)
{
    if (sound == 0) {
        return;
    }
    if (sound == 102) {
        if (NewRace()->getLocation()->locationID == kLOCATION_ARA1) {
            return;
        }
    }
    if (mLoadingLoopHandle >= 0) {
        return;
    }
    if (inst->m_pActiveNode == 0) {
        return;
    }
    int i;
    for (i = 0; i < 30; i++) {
        if (AttachedSounds[i].used == true && AttachedSounds[i].inst == inst && AttachedSounds[i].patch == sound) {
            BANKMONITOR_StopHandle(AttachedSounds[i].handle, MONITOR_BANK, 0.0f);
            AttachedSounds[i].used = 0;
            break;
        }
    }
    for (i = 0; i < 30; i++) {
        if (AttachedSounds[i].used == 0) {
            AttachedSounds[i].used = 1;
            break;
        }
    }
    if (i == 30) {
        return;
    }
    AttachedSounds[i].inst = inst;
    if (mesh == tAttachSoundStruct::kModelMesh) {
        AttachedSounds[i].pos = GetOffset(*inst->m_pActiveNode->getRootTransform());
    } else if (inst->m_pActiveNode->hasAnimMats()) {
        AttachedSounds[i].pos = GetOffset(*inst->m_pActiveNode->getAnimMat(mesh));
    } else {
        AttachedSounds[i].pos = GetOffset(*(t4Matrix*)inst->m_fmTransform.m);
    }
    AttachedSounds[i].mesh = mesh;
    int bank;
    int patch;
    if (sound < 100) {
        bank = kBANK_Mountain;
        patch = sound;
    } else if (sound < 150) {
        bank = kBANK_Track0;
        patch = sound - 100;
    } else if (sound < 200) {
        bank = kBANK_Track1;
        patch = sound - 150;
    } else {
        bank = kBANK_Transport;
        patch = sound - 200;
    }
    float radius = WORLD_RADIUS;
    int maxVolume = 80;
    AttachedSounds[i].patch = sound;
    if (sound == 201) {
        if (((cBENewRaceInterface*)cAudioInterface::getBE()->getInterface(kInt_Newrace))->getLocation()->locationID
            == kLOCATION_ABA1) {
            radius = 400.0f;
            maxVolume = 50;
        }
    }
    SFX_Begin(bank, patch);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    OPTS_Position(&AttachedSounds[i].pos);
    OPTS_Radius(radius, -1.0f);
    OPTS_MapToMaxVol(maxVolume);
    AttachedSounds[i].handle = SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", DetachSound__9cSSXAudioP15tInstanceRecordii);
#ifdef SKIP_ASM
void cSSXAudio::DetachSound(tInstanceRecord* inst, int sound, int mesh)
{
    for (int i = 0; i < 30; i++) {
        if (AttachedSounds[i].used == true && AttachedSounds[i].inst == inst && AttachedSounds[i].patch == sound) {
            BANKMONITOR_StopHandle(AttachedSounds[i].handle, MONITOR_BANK, 0.0f);
            AttachedSounds[i].used = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", InitAttachedSounds__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::InitAttachedSounds()
{
    for (int i = 0; i < 30; i++) {
        AttachedSounds[i].used = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", UpdateAttachedSounds__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::UpdateAttachedSounds()
{
    for (int i = 0; i < 30; i++) {
        if (AttachedSounds[i].used == true) {
            if (AttachedSounds[i].inst->m_pActiveNode == 0) {
                BANKMONITOR_StopHandle(AttachedSounds[i].handle, MONITOR_BANK, 0.0f);
                AttachedSounds[i].used = 0;
            } else if (AttachedSounds[i].mesh == tAttachSoundStruct::kModelMesh) {
                t4Vector pos = GetOffset(*AttachedSounds[i].inst->m_pActiveNode->getRootTransform());
                AttachedSounds[i].pos = pos;
            } else if (AttachedSounds[i].inst->m_pActiveNode->hasAnimMats()) {
                t4Vector pos = GetOffset(*AttachedSounds[i].inst->m_pActiveNode->getAnimMat(AttachedSounds[i].mesh));
                AttachedSounds[i].pos = pos;
            } else {
                t4Vector pos = GetOffset(*(t4Matrix*)AttachedSounds[i].inst->m_fmTransform.m);
                AttachedSounds[i].pos = pos;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", ResetAttachedSounds__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::ResetAttachedSounds()
{
    for (int i = 0; i < 30; i++) {
        if (AttachedSounds[i].used == true) {
            BANKMONITOR_StopHandle(AttachedSounds[i].handle, MONITOR_BANK, 0.0f);
            AttachedSounds[i].used = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", Punch__9cSSXAudioP6cRiderT1);
#ifdef SKIP_ASM
void cSSXAudio::Punch(cRider* rider, cRider* opponent)
{
    if (!rider->isLocalHuman() && !opponent->isLocalHuman()) {
        return;
    }
    if (PlayHistoryExists(kPlayEvent_Punch, 0)) {
        return;
    }
    SFX_Begin(kBANK_Main, 90);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    OPTS_Position(&rider->mPosition);
    OPTS_Viewport(GetClosestCamera(rider));
    int handle = SFX_End();
    PlayHistoryAdd(kPlayEvent_Punch, handle, MONITOR_Counter() + 50, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", RiderCollision__9cSSXAudioP6cRiderT1);
#ifdef SKIP_ASM
// Two riders bump into each other.
void cSSXAudio::RiderCollision(cRider* rider, cRider* opponent)
{
    if (CameraInRange(*rider->getPosition(), BOARD_RADIUS) < 0) {
        return;
    }
    if (!InCameraView(*rider->getPosition(), BOARD_RADIUS)) {
        return;
    }
    if (!rider->isLocalHuman() && !opponent->isLocalHuman()) {
        return;
    }
    if (PlayHistoryExists(kPlayEvent_RiderCollision, 0)) {
        return;
    }
    // retail adds the two velocities; a collision's force would be their difference
    t4Vector sum = *rider->getVelocity() + *opponent->getVelocity();
    int volume = (int)AudioTable::evaluateByIndex(1, (float)(int)Vec4Length(sum));
    SFX_Begin(kBANK_Main, 54);
    OPTS_Vol(volume);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    OPTS_Radius(BOARD_RADIUS, -1.0f);
    OPTS_Viewport(GetClosestCamera(rider));
    OPTS_Position(&rider->mPosition);
    int handle = SFX_End();
    PlayHistoryAdd(kPlayEvent_RiderCollision, handle, MONITOR_Counter() + 50, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", WallCollision__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::WallCollision(cRider* rider)
{
    if (!IS_LISTENER(rider)) {
        return;
    }
    if (PlayHistoryExists(kPlayEvent_WallCollision, 0)) {
        return;
    }
    SFX_Begin(kBANK_Main, 54);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    OPTS_Radius(BOARD_RADIUS, -1.0f);
    OPTS_Viewport(GetClosestCamera(rider));
    OPTS_Position(&rider->mPosition);
    int handle = SFX_End();
    PlayHistoryAdd(kPlayEvent_WallCollision, handle, MONITOR_Counter() + 50, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", KnockdownSFX__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The chime for knocking a rival down, a quarter of a second after the hit.
void cSSXAudio::KnockdownSFX(cRider* rider)
{
    if (IS_LISTENER(rider)) {
        MONITOR_Create(250, (tMonitorCallback)&cBankSys::Play2DCallback,
                       GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0), kBANK_Main, 114, 127, 0);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", TurboUseCheck__9cSSXAudioP16cMonitorInstance);
#ifdef SKIP_ASM
int cSSXAudio::TurboUseCheck(cMonitorInstance*)
{
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", TurboOn__9cSSXAudioP6cRiderb);
#ifdef SKIP_ASM
// The boost's roar. It plays once however many boosts overlap; `first` adds the kick at the start.
void cSSXAudio::TurboOn(cRider* rider, bool first)
{
    if (ReplayMode()) {
        return;
    }
    if (!IS_LISTENER(rider)) {
        return;
    }
    MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::TurboUseCheck);
    int patch = 122;
    if (mTurboRef == 0) {
        SFX_Begin(kBANK_Main, patch);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        mTurboHandle = SFX_End();
    }
    if (first) {
        SFX_Begin(kBANK_Main, 74);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        SFX_End();
    }
    mTurboRef++;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", TurboOff__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::TurboOff(cRider* rider)
{
    if (ReplayMode()) {
        return;
    }
    if (IS_LISTENER(rider)) {
        mTurboRef--;
        if (mTurboRef <= 0) {
            if (mTurboRef == 0) {
                BANKMONITOR_StopHandle(mTurboHandle, MONITOR_BANK, 0.0f);
            }
            mTurboRef = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", TurboDeny__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The player asks for a boost and has none.
void cSSXAudio::TurboDeny(cRider* rider)
{
    if (ReplayMode()) {
        return;
    }
    if (!IS_LISTENER(rider)) {
        return;
    }
    MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::TurboUseCheck);
    SFX_Begin(kBANK_Main, 108);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
    SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", MaxPowerEvent__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The boost bar is full: a chime, and the announcer.
void cSSXAudio::MaxPowerEvent(cRider* rider)
{
    if (ReplayMode()) {
        return;
    }
    if (!IS_LISTENER(rider)) {
        return;
    }
    if (rider->isPastFinishLine()) {
        return;
    }
    MONITOR_Create(400, (tMonitorCallback)&cBankSys::Play2DCallback,
                   GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0), kBANK_Main, 107, 127, 0);
    if (rider->mUberLevel == eUS_SuperUberMax) {
        SpeakArcadeResult(rider, 0x10);
    } else if (rider->mUberLevel >= 5) {
        SpeakArcadeResult(rider, 0x8);
    } else {
        SpeakArcadeResult(rider, 0x4);
    }
    MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::TurboUseCheck);
    if (mTurboRef != 0) {
        return;
    }
    MONITOR_Create(3000, (tMonitorCallback)&cSSXAudio::TurboUseCheck, rider, 0, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", LoseMaxPowerEvent__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The boost bar is no longer full.
void cSSXAudio::LoseMaxPowerEvent(cRider* rider)
{
    if (ReplayMode()) {
        return;
    }
    if (!IS_LISTENER(rider)) {
        return;
    }
    int play = 1;
    if (rider->isPastFinishLine()) {
        play = 0;
    }
    if ((cPauseState_Flags & 1) || cAudioInterface::getGame()->Replay->isPauseAI()) {
        play = 0;
    }
    if (cAudioInterface::getGame()->mCurrentStateID != kGFSM_Riding) {
        play = 0;
    }
    if (play) {
        SFX_Begin(kBANK_Main, 105);
        OPTS_Vol(127);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        SFX_End();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", UberRailDeny__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::UberRailDeny(cRider* rider)
{
    if (ReplayMode()) {
        return;
    }
    if (IS_LISTENER(rider)) {
        SFX_Begin(kBANK_Main, 108);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        SFX_End();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", ChangePosition__9cSSXAudioP6cRiderN21ii);
#ifdef SKIP_ASM
// A rider's place in the race changes: a chime for the lead, and the riders' taunts.
void cSSXAudio::ChangePosition(cRider* rider, cRider* prevPosRider, cRider* nextPosRider, int prevPos, int pos)
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_RACE && !IsRivalTimeEvent()) {
        return;
    }
    if (cAudioInterface::getGame()->mCurrentStateID != kGFSM_Riding) {
        return;
    }
    if (!IS_LISTENER(rider)) {
        cRider* focus = HeardRider(this);
        if (focus != rider) {
            return;
        }
    }
    int numPlayers = cAudioInterface::getAI()->getNumPlayers();
    if (numPlayers + cAudioInterface::getAI()->getNumComputers() < 2) {
        return;
    }
    if (pos == 0 && !PlayHistoryExists(kPlayEvent_TakeLead, 0) && !ReplayMode()) {
        SFX_Begin(kBANK_Main, 109);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        int handle = SFX_End();
        PlayHistoryAdd(kPlayEvent_TakeLead, handle, MONITOR_Counter() + 200, 0, 0);
    }
    if (pos < prevPos) {
        if (prevPosRider != 0) {
            SpeakOvertake(rider, prevPosRider);
        }
    } else {
        if (nextPosRider != 0) {
            SpeakOvertake(nextPosRider, rider);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PlayerResetEvent__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The rider is put back on the course.
void cSSXAudio::PlayerResetEvent(cRider* rider)
{
    if (IS_LISTENER(rider) && !ReplayMode()) {
        SFX_Begin(kBANK_Main, 123);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
        SFX_End();
    }
    WipeoutSlideEnd(rider);
    WipeoutTumbleEnd(rider);
    if (mTurboRef > 0) {
        TurboOff(rider);
    }
    cRider* focus = HeardRider(this);
    if (rider == focus) {
        RestartMusicRamp(rider);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", Tweak__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::Tweak(cRider* rider)
{
    if (IS_LISTENER(rider)) {
        SFX_Begin(kBANK_Main, 119);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        SFX_End();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PointsEvent__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
// A tick for every hundred points.
void cSSXAudio::PointsEvent(cRider* rider, int points)
{
    if (ReplayMode()) {
        return;
    }
    if (IS_LISTENER(rider)) {
        int value = points % 100;
        if (value < mPointsLastValue) {
            if (!IsSoundOver(mPointsEventHandle)) {
                BANKMONITOR_StopHandle(mPointsEventHandle, MONITOR_BANK, 0.0f);
            }
            SFX_Begin(kBANK_Main, 77);
            OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
            mPointsEventHandle = SFX_End();
        }
        mPointsLastValue = value;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BoostBar__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The boost bar starts to fill: its ticks begin at the lowest pitch again.
void cSSXAudio::BoostBar(cRider* rider)
{
    if (IS_LISTENER(rider)) {
        int view = ViewOf(rider);
        mBoostBarPitchMult[view] = kNoBend;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", UpdateBoostBar__9cSSXAudio);
#ifdef SKIP_ASM
// A tick for every tenth of the boost bar that fills, each a little higher, and the beeps of the uber time running out:
// every second below 6.5 s, every half second below 2.5 s.
void cSSXAudio::UpdateBoostBar()
{
    if (ReplayMode()) {
        return;
    }
    cBE::getBE()->getInterface(kInt_Newrace);
    int numViews = 1;
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        numViews = 2;
    }
    for (int i = 0; i < numViews; i++) {
        cRider* viewRider = cAudioInterface::getAI()->getRider(i);
        PC_HOOK(boost_bar_rider, i, &viewRider); // PC: online, the local human whatever its slot (pc/net/race.cpp)
        if (IS_LISTENER(viewRider)) {
            cRider* rider = cAudioInterface::getAI()->getRider(i);
            PC_HOOK(boost_bar_rider, i, &rider);
            int tenths = (int)FloorF(rider->mMetrix->getHUDfx(kHFX_CurrentPower)->getAnimPercent() * 10.0f);
            if (mBoostBarPreviousValue[i] < tenths && tenths > 0) {
                MONITOR_Create(150, (tMonitorCallback)&cBankSys::Play2DCallbackWithPitchMult,
                               GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0), kBANK_Main, 101, 127,
                               mBoostBarPitchMult[ViewOf(rider)]);
                mBoostBarPitchMult[ViewOf(rider)] += 0x100;
            }
            mBoostBarPreviousValue[i] = tenths;
            int halfSeconds = (int)FloorF(rider->mUberTimer * 2.0f);
            if (halfSeconds > 0) {
                if (halfSeconds == mUberSecPreviousValue[i] - 1) {
                    if (halfSeconds >= 13) {
                    } else if ((halfSeconds & 1) && halfSeconds >= 5) {
                    } else {
                        int play = 1;
                        if (rider->isPastFinishLine()) {
                            play = 0;
                        }
                        if ((cPauseState_Flags & 1) || cAudioInterface::getGame()->Replay->isPauseAI()) {
                            play = 0;
                        }
                        if (cAudioInterface::getGame()->mCurrentStateID != kGFSM_Riding) {
                            play = 0;
                        }
                        if (play) {
                            SFX_Begin(kBANK_Main, 104);
                            OPTS_Vol(127);
                            OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
                            SFX_End();
                        }
                    }
                }
            }
            mUberSecPreviousValue[i] = halfSeconds;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", StartUberSpin__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::StartUberSpin(cRider* rider)
{
    if (ReplayMode()) {
        return;
    }
    if (IS_LISTENER(rider)) {
        if (mUberSpinHandle != kNoUberSpinHandle) {
            BANKMONITOR_StopHandle(mUberSpinHandle, MONITOR_BANK, 0.0f);
        }
        SFX_Begin(kBANK_Main, 102);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        mUberSpinHandle = SFX_End();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", EndUberSpin__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// Without a rider it stops the sound whoever spins.
void cSSXAudio::EndUberSpin(cRider* rider)
{
    if (rider != 0) {
        if (!IS_LISTENER(rider)) {
            return;
        }
    }
    if (mUberSpinHandle != kNoUberSpinHandle) {
        BANKMONITOR_StopHandle(mUberSpinHandle, MONITOR_BANK, 0.0f);
        mUberSpinHandle = kNoUberSpinHandle;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", LandedUberTrick__9cSSXAudioP6cRiderii);
#ifdef SKIP_ASM
// From four uber tricks on the announcer has something to say too.
void cSSXAudio::LandedUberTrick(cRider* rider, int iNum, int iPrevious)
{
    if (ReplayMode()) {
        return;
    }
    if (IS_LISTENER(rider)) {
        SFX_Begin(kBANK_Main, 103);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        SFX_End();
        int total = iPrevious + iNum;
        if (iPrevious < 4) {
            if (total >= 4) {
                if (total < 9) {
                    SpeakArcadeUberMilestone(rider, 1);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", UpdateLandedUber__9cSSXAudio);
#ifdef SKIP_ASM
// The announcer's line for the highest uber level, once, when the player reaches it.
void cSSXAudio::UpdateLandedUber()
{
    if (ReplayMode()) {
        return;
    }
    cRider* rider = HeardRider(this);
    if (rider->mViewIndex == mUberViewIndex) {
        if (rider->mUberLevel == eUS_SuperUberMax && mLastUberLevel != rider->mUberLevel
            && cAudioInterface::getGame()->mCurrentStateID == kGFSM_Riding) {
            SpeakArcadeUberMilestone(rider, 2);
        }
    } else {
        mUberViewIndex = rider->mViewIndex;
    }
    mLastUberLevel = rider->mUberLevel;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", LandedMonsterCombo__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::LandedMonsterCombo(cRider* rider)
{
    if (IS_LISTENER(rider)) {
        SpeakArcadeUberMilestone(rider, 8);
    }
}
#endif

INCLUDE_ASM("sound/ssxSFX", func_0029B818);

//100%
INCLUDE_ASM("sound/ssxSFX", SwapBankStopped__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SwapBankStopped()
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BindingsOn__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::BindingsOn(cRider* rider)
{
    if (IS_LISTENER(rider)) {
        SFX_Begin(kBANK_Main, 80);
        OPTS_Vol(127);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
        OPTS_Position(&rider->mPosition);
        OPTS_Viewport(GetClosestCamera(rider));
        SFX_End();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BindingsOff__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::BindingsOff(cRider* rider)
{
    if (IS_LISTENER(rider)) {
        SFX_Begin(kBANK_Main, 81);
        OPTS_Vol(127);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
        OPTS_Position(&rider->mPosition);
        OPTS_Viewport(GetClosestCamera(rider));
        SFX_End();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", UndoBindings__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::UndoBindings(cRider* rider)
{
    if (IS_LISTENER(rider)) {
        SFX_Begin(kBANK_Main, 82);
        OPTS_Vol(127);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
        OPTS_Position(&rider->mPosition);
        OPTS_Viewport(GetClosestCamera(rider));
        SFX_End();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", CountdownStart__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::CountdownStart()
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", CountdownBeep__9cSSXAudioi);
#ifdef SKIP_ASM
// The start gate's three beeps. The first fades the menu's or the peak's music out, the last loads the race's song and
// holds it until the gate drops.
void cSSXAudio::CountdownBeep(int secondsLeft)
{
    if (ReplayMode()) {
        return;
    }
    SFX_Begin(kBANK_Main, 78);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    SFX_End();
    if (secondsLeft == 3) {
        int tag = GetSongTag();
        if (tag == kSONGTAG_CharTune || tag == kSONGTAG_Peak1 || tag == kSONGTAG_Peak2 || tag == kSONGTAG_Peak3) {
            if (mRaceMusicOn) {
                FadeOut(2.0f);
            }
        }
    }
    if (secondsLeft == 1) {
        int tag = GetSongTag();
        if (!mSongPlaying || tag == kSONGTAG_CharTune || tag == kSONGTAG_Peak1 || tag == kSONGTAG_Peak2
            || tag == kSONGTAG_Peak3) {
            if (mRaceMusicOn) {
                PickRandomSong();
                StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
                PauseSong();
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", CountdownGateDrop__9cSSXAudio);
#ifdef SKIP_ASM
// The gate drops: its bang, the music, and the DJ, who says which song it is.
void cSSXAudio::CountdownGateDrop()
{
    ResumeSong();
    ResetLastMusicState();
    mGruntCycle = cAudioInterface::getGame()->AI->AITick;
    SFX_Play2D(kBANK_Main, 98);
    if (!ReplayMode()) {
        SFX_Begin(kBANK_Main, 94);
        OPTS_Vol(127);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        SFX_End();
    }
    if (mRaceMusicOn) {
        SetMusicState(0);
    }
    cBE::getBE()->getInterface(kInt_Newrace);
    if (!PlayHistoryExists(kPlayEvent_Start, 0)) {
        int gamePath = cBENewRaceInterface_newRace.cGamePath;
        if (gamePath == kGAMEPATH_SINGLEEVENT) {
            StartDJIntro();
        } else if (gamePath == kGAMEPATH_MULTIPLAYER) {
            StartDJIntro();
        } else {
            cGameModeMan* gameModeMan = SSXApp->GameModeMan;
            if (gameModeMan->bIsLastHeat) {
                SpeakPALine8387();
                StartNextSpeech(0);
                if (IsRaceEvent() || IsSlopestyleEvent()) {
                    mSongAnnouncePending = 1;
                    mSongAnnounceNum = GetCurrentSongSedValue();
                }
            } else {
                int heat = gameModeMan->iHeatNum;
                if (heat == cGameModeMan::kHeat1) {
                    mSongAnnouncePending = 1;
                    mSongAnnounceNum = GetCurrentSongSedValue();
                } else if (heat == cGameModeMan::kHeat2) {
                    if (IsRaceEvent() || IsSlopestyleEvent()) {
                        mSongAnnouncePending = 1;
                        mSongAnnounceNum = GetCurrentSongSedValue();
                    }
                }
            }
        }
    }
    if (!mRaceMusicOn) {
        if (!ReplayMode()) {
            mRaceMusicOn = 1;
            SetMusicState(37);
        } else if (mReplaySongPlaying) {
            SetMusicState(37);
        }
    }
    PlayHistoryUpdateTime(kPlayEvent_Start, MONITOR_Counter() + 50, 0);
    mGateDropHeat = SSXApp->GameModeMan->iHeatNum;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", UpdateTimedEvent__9cSSXAudio);
#ifdef SKIP_ASM
// The beeps at the end of a timed event: 10, 8 and 6 seconds, then every second.
void cSSXAudio::UpdateTimedEvent()
{
    if (ReplayMode()) {
        return;
    }
    cGameModeMan* gameModeMan = SSXApp->GameModeMan;
    if (gameModeMan == 0) {
        return;
    }
    int hasClock = 0;
    if (gameModeMan->bIsTimedEvent) {
        hasClock = ((cBERules_mRules.MyRules.Flags >> 9) & 1) ^ 1;
    }
    if (!hasClock && !PC_HOOK_HANDLED(net_finish_clock_sound)) { // PC: online, a Race's countdown (pc/net/leaver.cpp)
        return;
    }
    int elapsed = (int)((float)cAudioInterface::getAI()->getEventTimerTick() * (1.0f / 60.0f));
    int secondsLeft = ((int)(unsigned int)((float)gameModeMan->uiTimeLimit * (1.0f / 60.0f)) - elapsed) % 3600;
    PC_HOOK(net_sound_clock, &secondsLeft); // PC: online Jam: the local rider's own clock (pc/net/format.cpp)
    if (secondsLeft <= 0) {
        return;
    }
    if (secondsLeft != mLastTime && secondsLeft < 11
        && (secondsLeft == 10 || secondsLeft == 8 || secondsLeft == 6 || secondsLeft < 5)) {
        MONITOR_Create(450, (tMonitorCallback)&cBankSys::Play2DCallback,
                       GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0), kBANK_Main, 78, 127, 0);
    }
    mLastTime = secondsLeft;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PauseSFX__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::PauseSFX()
{
    if (!mSFXPaused) {
        mSFXPaused = 1;
        MONITOR_Pause();
        BANKMONITOR_Pause();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", ResumeSFX__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::ResumeSFX()
{
    if (mSFXPaused) {
        mSFXPaused = 0;
        BANKMONITOR_Resume();
        MONITOR_Resume();
        BANKMONITOR_CameraChange();
        gWorldTriggerManager->TouchAllUsed();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PlayIconSound__9cSSXAudio9eIconTypeP6cRiderf);
#ifdef SKIP_ASM
// A pickup, and for a multiplier the announcer as well.
void cSSXAudio::PlayIconSound(eIconType icon, cRider* rider, float multiplier)
{
    if (rider != 0) {
        if (!IS_LISTENER(rider)) {
            return;
        }
    }
    int patch = 116;
    if (icon == keIcon_SpeedBoost) {
        patch = 112;
    } else if (icon == keIcon_TrickBoost) {
        patch = 113;
    } else if (icon == keIcon_TrickMultiplier) {
        patch = 117;
    } else if (icon == keIcon_Points) {
        patch = 118;
    }
    SFX_Begin(kBANK_Main, patch);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
    SFX_End();
    if (icon == keIcon_TrickMultiplier) {
        if (multiplier == 2.0f) {
            SpeakArcadeMultiplier(rider, 1);
        } else if (multiplier == 3.0f) {
            SpeakArcadeMultiplier(rider, 2);
        } else if (multiplier == 5.0f) {
            SpeakArcadeMultiplier(rider, 4);
        } else if (multiplier == 10.0f) {
            SpeakArcadeMultiplier(rider, 8);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", UpdateTrackBanks__9cSSXAudio);
#ifdef SKIP_ASM
// The player rides on to another part of the mountain: the old part's sounds fade out in five seconds.
void cSSXAudio::UpdateTrackBanks()
{
    cRider* rider = cAudioInterface::getAI()->getRider(0);
    int patchRID = rider->mGroundPolyId.m_uiRID;
    int onPatch = patchRID != -1;
    if (onPatch) {
        if ((patchRID & 0xFF) != (mLastPatchRID & 0xFF)) {
            mLastPatchRID = patchRID;
            if (rider->mGroundMaterial < 22) {
                StartTone();
            } else {
                StopTone(5.029984f);
                BANKMONITOR_StopBank(BANK_Handle(kBANK_Track0), 5.029984f);
                BANKMONITOR_StopBank(BANK_Handle(kBANK_Track1), 5.029984f);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", StartTone__9cSSXAudio);
#ifdef SKIP_ASM
// The tone of the part of the mountain the rider is on, from the bank that came with it.
void cSSXAudio::StartTone()
{
    if (mTrackBankLoaded[1]) {
        SFX_Begin(kBANK_Track1, 0);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
        mToneHandle = SFX_End();
    }
    mPlayingTone = 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", UpdateTone__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::UpdateTone()
{
    if (mPlayingTone) {
        if (IsSoundOver(mToneHandle)) {
            StopTone(0.0f);
            StartTone();
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", StopTone__9cSSXAudiof);
#ifdef SKIP_ASM
void cSSXAudio::StopTone(float FadeTime)
{
    if (mPlayingTone) {
        if (mToneHandle >= 0) {
            BANKMONITOR_StopHandle(mToneHandle, MONITOR_BANK, FadeTime);
            mToneHandle = -1;
        }
        mPlayingTone = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", SetBigChallengeStarting__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::SetBigChallengeStarting()
{
    mBigChallengeStarting = 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BigChallengeBegin__9cSSXAudioUi);
#ifdef SKIP_ASM
// A Big Challenge has its own music state by its kind. In a peak's own song, the location's music starts instead.
// FAKEMATCH: the loop that runs once, at the end; without it two registers swap.
void cSSXAudio::BigChallengeBegin(unsigned int mission)
{
    // PC: a co-op career: only on the machine of the challenge's rider (pc/ctm)
    if (PC_HOOK_HANDLED(career_mission_sound, 0)) {
        return;
    }
    mBigChallengeStarting = 0;
    WipeoutSlideEnd(cAudioInterface::getAI()->getRider(0));
    WipeoutTumbleEnd(cAudioInterface::getAI()->getRider(0));
    EndUberSpin(0);
    if (IsOverlayArmed()) {
        if (IsMusicRadioMode()) {
            SendMusicEvent(8);
        }
        ClearOverlayArmed();
    }
    if (mRadioModeID == kRADIOMODE_MOUNTAIN) {
        return;
    }
    int tag = GetSongTag();
    if (tag == kSONGTAG_Peak1 || tag == kSONGTAG_Peak2 || tag == kSONGTAG_Peak3) {
        MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::PostMusicRequest);
        MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent);
        MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::RetrySwitchToNextSong);
        SetLastMusicState(18);
        PickRandomSong();
        StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
        return;
    }
    int state = -1;
    mCurBigChallengeType = ((cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission))->getAudioType(mission);
    switch (mCurBigChallengeType) {
    case 1:
        state = 33;
        break;
    case 2:
        state = 34;
        break;
    case 3:
        state = 38;
        break;
    case 0:
    case 4:
        state = -1;
        break;
    }
    do {
        if (StartOverlay()) {
            SetMusicState(state);
            mInBigChallenge = 1;
        }
        ClearOverlayArmed();
    } while (0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BigChallengeComplete__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::BigChallengeComplete()
{
    if (PC_HOOK_HANDLED(career_mission_sound, 1)) { // PC: as in BigChallengeBegin
        return;
    }
    if (mInBigChallenge) {
        SetMusicState(39);
        mCurBigChallengeType = 0;
        mInBigChallenge = 0;
    }
    SFX_Begin(kBANK_Main, 109);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
    SFX_End();
    SpeakArcadeResult(cAudioInterface::getAI()->getRider(0), 1);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BigChallengeFailed__9cSSXAudiob);
#ifdef SKIP_ASM
void cSSXAudio::BigChallengeFailed(bool quit)
{
    if (PC_HOOK_HANDLED(career_mission_sound, 2)) { // PC: as in BigChallengeBegin
        return;
    }
    if (mInBigChallenge) {
        if (!quit) {
            MenuSound(keMenuSoundType_IGOverlayPopup);
        }
        WipeoutSlideEnd(cAudioInterface::getAI()->getRider(0));
        WipeoutTumbleEnd(cAudioInterface::getAI()->getRider(0));
        EndUberSpin(0);
        SetMusicState(39);
        mCurBigChallengeType = 0;
        mInBigChallenge = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HandPlantSound__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::HandPlantSound(cRider* rider)
{
    if (IS_LISTENER(rider)) {
        SFX_Begin(kBANK_Main, 97);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        SFX_End();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", Avalanche__9cSSXAudiob);
#ifdef SKIP_ASM
// The rumble of the avalanches near the focus rider: one loop, however many run.
void cSSXAudio::Avalanche(bool on)
{
    if (on) {
        if (++mAvalancheInstanceCount == 1) {
            int view = -1;
            if (ReplayMode()) {
                view = 0;
            }
            cRider* rider = GetFocusRider(view);
            mpAvalancheRiderIndex = rider->getAIIndex();
            mAvalancheData = cAvalanche::getAvalancheDataByPosition(t3Vector(*rider->getPosition()));
            SFX_Begin(kBANK_Track0, 2);
            OPTS_Vol(GetAvalancheVolume(&mAvalancheData));
            OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
            OPTS_Position(&mAvalancheData.m_averagePosition);
            OPTS_Radius(BOARD_RADIUS, -1.0f);
            OPTS_Callback((tSndCallback)&cSSXAudio::HandleAvalanche);
            OPTS_Viewport(GetClosestCamera(rider));
            OPTS_ExternalVol(true);
            mAvalancheLoopHandle = SFX_End();
        }
    } else {
        if (--mAvalancheInstanceCount == 0) {
            BANKMONITOR_StopHandle(mAvalancheLoopHandle, MONITOR_BANK, 2.0f);
            BANKMONITOR_DestroyAll((tSndCallback)&cSSXAudio::HandleAvalanche);
            for (int i = 0; i < 3; i++) {
                mAvalancheHitHandles[i] = -1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", GetAvalancheVolume__9cSSXAudioP24tAvalanchePositionalData);
#ifdef SKIP_ASM
int cSSXAudio::GetAvalancheVolume(tAvalanchePositionalData* data)
{
    float volume = (100.0f - data->m_distance * 0.01f) * 1.27f * data->m_averageScale;
    int clamped = (int)(volume * 8.466667f);
    if (clamped > 127) {
        clamped = 127;
    }
    if (clamped < 0) {
        clamped = 0;
    }
    volume = clamped;
    return (int)volume;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", HandleAvalanche__9cSSXAudioP20cBankMonitorInstancef);
#ifdef SKIP_ASM
void cSSXAudio::HandleAvalanche(cBankMonitorInstance* sound, float)
{
    if (mpAvalancheRiderIndex < cAudioInterface::getAI()->getNumRiders()) {
        cRider* rider = cAudioInterface::getAI()->getRider(mpAvalancheRiderIndex);
        mAvalancheData = cAvalanche::getAvalancheDataByPosition(t3Vector(*rider->getPosition()));
        sound->mBaseVol = GetAvalancheVolume(&mAvalancheData);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", AvalancheGroundHit__9cSSXAudioRC8t4Vector);
#ifdef SKIP_ASM
void cSSXAudio::AvalancheGroundHit(const t4Vector& position)
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", AvalancheObjectHit__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::AvalancheObjectHit()
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", BonusSFX__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::BonusSFX()
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", ResetWipeoutRecoverHit__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::ResetWipeoutRecoverHit(cRider* rider)
{
    int view = ViewOf(rider);
    mLastWipeoutRecoverPercent[view] = 0.0f;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PlayWipeoutRecoverHit__9cSSXAudioP6cRiderf);
#ifdef SKIP_ASM
// The button the player hammers to get up again: its sound rises in five steps with the recovery.
void cSSXAudio::PlayWipeoutRecoverHit(cRider* rider, float percent)
{
    if (ReplayMode()) {
        return;
    }
    if (IS_LISTENER(rider)) {
        int view = ViewOf(rider);
        float last = mLastWipeoutRecoverPercent[view];
        unsigned short pitchMult = (int)(MinOf(percent, last) * 5.0f) * 80 + kNoBend;
        SFX_Begin(kBANK_Main, 95);
        OPTS_Vol(127);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        OPTS_PitchMult(pitchMult);
        SFX_End();
        mLastWipeoutRecoverPercent[view] = percent;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", PlayWipeoutRecoverFull__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The rider gets up: once a wipeout.
void cSSXAudio::PlayWipeoutRecoverFull(cRider* rider)
{
    if (ReplayMode()) {
        return;
    }
    if (IS_LISTENER(rider)) {
        int view = ViewOf(rider);
        if (mLastWipeoutRecoverPercent[view] == 1.0f) {
            return;
        }
        SFX_Begin(kBANK_Main, 96);
        OPTS_Vol(127);
        OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_ArcadeSFX, 0));
        SFX_End();
        mLastWipeoutRecoverPercent[view] = 1.0f;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", StopRiderLoops__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::StopRiderLoops()
{
    WipeoutSlideEnd(cAudioInterface::getAI()->getRider(0));
    WipeoutTumbleEnd(cAudioInterface::getAI()->getRider(0));
    EndUberSpin(0);
    if (mTurboRef > 0) {
        BANKMONITOR_StopHandle(mTurboHandle, MONITOR_BANK, 0.0f);
        mTurboRef = 0;
    }
}
#endif
