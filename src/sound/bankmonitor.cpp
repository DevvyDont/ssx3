#include "common.h"
#include "eefpu.h"
#include "placementnew.h"   // host build: STREAM_CreateInstance's new-expression
#include "vtable.h"
#include "sound/controller.h"
#include "sound/bankmonitor.h"
#include "sound/streaminstance.h"
#include "sound/soundsys.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/snd.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "sound/ssxaudio.h"
#include "sound/songinstance.h"
#include "ai/rider.h"           // host build: cSpeechSys::ApplyRequest reads the request's rider
#include "sound/ps2soundman.h"

#ifdef SKIP_ASM
extern "C" int cBankMonitorInstance_IsFree(cBankMonitorInstance* self);
extern "C" void cBankMonitorInstance_Update3D(cBankMonitorInstance* voice, cBankMonitor* bm, float v);
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", __20cBankMonitorInstance);
#ifdef SKIP_ASM
/**
 * Constructs a bank monitor instance: free (type 0), 0x8000 pitch, distance -1.0, the handles -1 / -30000.
 */
cBankMonitorInstance::cBankMonitorInstance()
{
    mLastPitch = 0x8000;
    mVolMultiplier = -1.0f;
    mLastVolume = -1;
    mLastAzimuth = -30000;
    mMonitorType = 0;
    mFading = 0;
    mCloseStateLocked = 0;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", _$_20cBankMonitorInstance);
#ifdef SKIP_ASM
/**
 * Destroys a bank monitor instance: nothing to release; deletes it when bit 0 of g++'s delete flag is set.
 */
cBankMonitorInstance::~cBankMonitorInstance()
{
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_DonePlaying);
#ifdef SKIP_ASM
extern "C" int SNDover(int h);
// PORT: the unit declares SNDSTRM_requeststatus(int, int); its second argument is a status buffer here.

/**
 * Returns whether the instance's sound has finished playing.
 *
 * By the type at +0: MONITOR_BANK (sample) asks SNDover under the sound critical section; MONITOR_MIDI (sequence)
 * checks SNDseqstatus for kSNDSEQ_Stopped or an error; MONITOR_STREAM (stream) reads the request status
 * (SNDSTRM_requeststatus) and reports done when it is kSNDREQUEST_Done or cannot be read. Any other type counts as
 * done.
 *
 * @return nonzero when done
 */
int cBankMonitorInstance::DonePlaying()
{
    int type = *(int*)this;
    switch (type) {
    case MONITOR_BANK: {
        SNDSYS_entercritical();
        int result = SNDover(mHandle) != 0;
        SNDSYS_leavecritical();
        return result;
    }
    case MONITOR_MIDI: {
        SNDSYS_entercritical();
        int result = SNDseqstatus(mHandle);
        SNDSYS_leavecritical();
        return result == kSNDSEQ_Stopped || result < 0;
    }
    case MONITOR_STREAM: {
        int st[4];
        SNDSYS_entercritical();
        if (SNDSTRM_requeststatus(mHandle, st) >= 0) {
            SNDSYS_leavecritical();
            return st[0] == kSNDREQUEST_Done;
        }
        SNDSYS_leavecritical();
        return 1;
    }
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_Reset);
#ifdef SKIP_ASM
extern "C" void cBankMonitorInstance_StopSound(cBankMonitorInstance*);

/**
 * Stops an instance's sound and returns it to the free state.
 * Calls cBankMonitorInstance_StopSound, then sets the cached pitch (+0xB0) to 0x8000, the cached volume (+0xB4) to -1, the cached
 * position (+0xB8) to 0xFFFF and clears the type (+0), the stopping flag (+0x54) and +0x58.
 */
void cBankMonitorInstance::Reset()
{
    StopSound();
    mLastPitch = 0x8000;
    mLastVolume = -1;
    mMonitorType = 0;
    mFading = 0;
    mCloseStateLocked = 0;
    mLastAzimuth = 0xFFFF;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_IsFree);
#ifdef SKIP_ASM
/**
 * Returns whether an instance is free, releasing it if its sound has finished.
 *
 * An instance with no type (+0) is free. One without the auto-release flag (+0x9C) is never free. Otherwise it is free
 * once cBankMonitorInstance_DonePlaying says the sound is done, after cBankMonitorInstance_Reset resets it.
 *
 * @return true when free
 */
bool cBankMonitorInstance::IsFree()
{
    if (mMonitorType == MONITOR_NONE) {
        return true;
    }
    if (mCloseOnEnd == 0) {
        return false;
    }
    if (DonePlaying() == 0) {
        return false;
    }
    Reset();
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_DistSq);
#ifdef SKIP_ASM
/**
 * Returns the squared distance between two positions.
 *
 * @param posA  the first position
 * @param posB  the second position
 * @return the squared distance
 */
float cBankMonitorInstance::DistSq(float* posA, float* posB)
{
    float dx = posA[0] - posB[0];
    float dy = posA[1] - posB[1];
    float dz = posA[2] - posB[2];
    return dx * dx + dy * dy + dz * dz;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", ExpScale);
#ifdef SKIP_ASM
/**
 * Attenuates a volume by distance with a squared fall-off.
 *
 * The distance is reduced by 0.5 (not below 0); within @p range the result is vol * ((range - dist) / range)^2, beyond
 * it (or for a non-positive range) 0.
 *
 * @param vol  the full volume (On Tour Vol)
 * @param dist  the distance (On Tour Dist)
 * @param range  the distance at which the sound vanishes (On Tour Vanish)
 * @return the attenuated volume
 */
int ExpScale(int vol, float dist, float range)
{
    dist = dist - 0.5f;
    if (dist < 0.0f) {
        dist = 0.0f;
    }
    int result = 0;
    if (dist < range && 0.0f < range) {
        float falloff = (range - dist) / range;
        result = (int)(falloff * falloff * (float)vol);
    }
    return result;
}
#endif

//99.29%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_Dist2Vol__FPvi);
#ifdef SKIP_ASM
/**
 * Converts a distance to a volume for this instance (forwards to ExpScale).
 *
 * @param vol  the full volume (On Tour Vol)
 * @param dist  the distance (On Tour Dist)
 * @param range  the distance at which the sound vanishes (On Tour Vanish)
 * @return the attenuated volume
 */
int cBankMonitorInstance::Dist2Vol(int vol, float dist, float range)
{
    return ExpScale(vol, dist, range);
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_Doppler);
#ifdef SKIP_ASM
/**
 * Returns the Doppler pitch factor for a change in distance over a time step.
 * The speed @p delta / @p time is clamped to +-894.08 and mapped to (speed + 8000) / 8000.
 *
 * @param delta  change in distance (On Tour Delta)
 * @param time  time step (On Tour Time)
 * @return the pitch factor (1.0 for no motion)
 */
float cBankMonitorInstance::Doppler(float delta, float time)
{
    float speed = delta / time;
    if (speed < -894.07996f) {
        speed = -894.07996f;
    } else if (894.07996f < speed) {
        speed = 894.07996f;
    }
    return (speed + 8000.0f) * 0.000125f;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_SetBank__FPvii);
#ifdef SKIP_ASM
/**
 * Records a monitor instance's bank and patch (+0xC, +0x10).
 *
 * @param bank  the bank
 * @param patch  the patch
 */
void cBankMonitorInstance::SetBank(int bank, int patch)
{
    mRestartInfo.bank.mBank = bank;
    mRestartInfo.bank.mPatch = patch;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_SetStream);
#ifdef SKIP_ASM
/**
 * Records a monitor instance's stream: the stream instance (+0xC), the file name (+0x10) and the offset (+0x50).
 *
 * @param streamInst  the stream instance
 * @param name  the file name
 * @param fileOffset  the offset in the file
 */
void cBankMonitorInstance::SetStream(int streamInst, const char* name, int fileOffset)
{
    mRestartInfo.bank.mBank = streamInst;
    strcpy((char*)&mRestartInfo.bank.mPatch, name);
    mRestartInfo.stream.mOffset = fileOffset;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_SetMIDI__FPvii);
#ifdef SKIP_ASM
/**
 * Records a monitor instance's MIDI sequence and bank (+0xC, +0x10).
 *
 * @param midiData  the sequence data
 * @param bank  the bank
 */
void cBankMonitorInstance::SetMIDI(int midiData, int bank)
{
    mRestartInfo.bank.mBank = midiData;
    mRestartInfo.bank.mPatch = bank;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_SetLastDistance);
#ifdef SKIP_ASM
/**
 * Records a monitor instance's current distance: the square root of the monitor's Calc3DPos (vtable slot 6) for it,
 * stored at +0x5C.
 *
 * @param Monitor  the bank monitor
 */
void cBankMonitorInstance::SetLastDistance(cBankMonitor* Monitor)
{
    SNDPLAYOPTS opts;
    float distance;
    float distSq = Monitor->Calc3DPos(this, &opts);
    distance = SqrtF(distSq);
    mLastDist = distance;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_PosUpdate);
#ifdef SKIP_ASM
/**
 * Updates the 3D position (azimuth, elevation) of an instance's sound.
 *
 * Does nothing when the azimuth differs from the cached one (+0xB8) by less than 0x200; otherwise caches it and, by
 * type, calls SND3dpos (sample), SNDMIDI_azimuth (sequence) or cStreamInstance_Set3DPosition (stream at +0xC).
 *
 * @param pos  the azimuth (On Tour Azimuth)
 * @param elevation  the elevation (On Tour Elevation)
 */
void cBankMonitorInstance::PosUpdate(int pos, int elevation)
{
    int azimuthDiff = pos - mLastAzimuth;
    if (azimuthDiff >= -0x1FF && azimuthDiff <= 0x1FF) {
        return;
    }
    mLastAzimuth = pos;
    switch (*(int*)this) {
    case MONITOR_BANK:
        SNDSYS_entercritical();
        SND3dpos(mHandle, pos, elevation);
        SNDSYS_leavecritical();
        break;
    case MONITOR_MIDI:
        SNDSYS_entercritical();
        SNDMIDI_azimuth(mHandle, pos);
        SNDSYS_leavecritical();
        break;
    case MONITOR_STREAM:
        mRestartInfo.stream.mStreamID->Set3DPosition(pos, elevation);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_PitchUpdate);
#ifdef SKIP_ASM
/**
 * Sets the pitch multiplier of an instance's sound.
 *
 * The value is clamped to 0..0x3FFF (0x1000 = normal pitch) and ignored when within 0xFF of the cached pitch at +0xB0;
 * otherwise it is cached and applied by type: SNDpitchmult (sample), SNDMIDI_pitchmult (sequence) or cStreamInstance_SetPitch (stream
 * at +0xC). Note the parameter is named vol but is a pitch.
 *
 * @param vol  the pitch multiplier, 4.12 fixed point (On Tour Pitch)
 */
void cBankMonitorInstance::PitchUpdate(int vol)
{
    if (vol > 0x3FFF) {
        vol = 0x3FFF;
    }
    if (vol < 0) {
        vol = 0;
    }
    int pitchDiff = vol - mLastPitch;
    if (pitchDiff >= -0xFF && pitchDiff <= 0xFF) {
        return;
    }
    mLastPitch = vol;
    switch (*(int*)this) {
    case MONITOR_BANK:
        SNDSYS_entercritical();
        SNDpitchmult(mHandle, vol);
        SNDSYS_leavecritical();
        break;
    case MONITOR_MIDI:
        SNDSYS_entercritical();
        SNDMIDI_pitchmult(mHandle, vol);
        SNDSYS_leavecritical();
        break;
    case MONITOR_STREAM:
        mRestartInfo.stream.mStreamID->SetPitch(vol);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_VolUpdate);
#ifdef SKIP_ASM
/**
 * Sets the volume of an instance's sound, or stops it for -1.
 *
 * The volume is scaled by the factor at +0x90 when that is non-negative, clamped to 0..127 and ignored when within 4 of
 * the cached volume at +0xB4. A requested -1 stops the sound instead: SNDstop (sample), SNDseqstop (sequence)
 * or cStreamInstance_Purge__FPv (stream); other values go to SNDvol, SNDseqvol or cStreamInstance_SetBaseVolume__FPvi.
 *
 * @param vol  the volume 0..127, or -1 to stop (On Tour Vol)
 */
void cBankMonitorInstance::VolUpdate(int vol)
{
    int orig = vol;
    switch (*(int*)this) {
    case MONITOR_BANK: {
        if (mVolMultiplier >= 0.0f)
            vol = (int)(mVolMultiplier * (float)vol);
        if (vol > 127)
            vol = 127;
        int none = -1;
        if (vol <= none)
            vol = 0;
        if (mLastVolume >= 0) {
            int volDiff = vol - mLastVolume;
            if (volDiff >= -4 && volDiff <= 4)
                return;
        }
        mLastVolume = vol;
        SNDSYS_entercritical();
        if (orig == none)
            SNDstop(mHandle);
        else
            SNDvol(mHandle, vol);
        SNDSYS_leavecritical();
        break;
    }
    case MONITOR_MIDI: {
        if (mVolMultiplier >= 0.0f)
            vol = (int)(mVolMultiplier * (float)vol);
        if (vol > 127)
            vol = 127;
        int none = -1;
        if (vol <= none)
            vol = 0;
        if (mLastVolume >= 0) {
            int volDiff = vol - mLastVolume;
            if (volDiff >= -4 && volDiff <= 4)
                return;
        }
        mLastVolume = vol;
        SNDSYS_entercritical();
        if (orig == none)
            SNDseqstop(mHandle);
        else
            SNDseqvol(mHandle, vol);
        SNDSYS_leavecritical();
        break;
    }
    case MONITOR_STREAM: {
        if (mVolMultiplier >= 0.0f)
            vol = (int)(mVolMultiplier * (float)vol);
        if (vol > 127)
            vol = 127;
        int none = -1;
        if (vol <= none)
            vol = 0;
        if (mLastVolume >= 0) {
            int volDiff = vol - mLastVolume;
            if (volDiff >= -4 && volDiff <= 4)
                return;
        }
        mLastVolume = vol;
        if (orig == none)
            mRestartInfo.stream.mStreamID->Purge();
        else
            mRestartInfo.stream.mStreamID->SetBaseVolume(vol);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_StopSound);
#ifdef SKIP_ASM
/**
 * Starts fading an instance's sound out.
 *
 * Does nothing when already stopping (+0x54). Otherwise clears +0x8, sets +0x54 and starts an automatic volume ramp
 * (0x19, -1) on the sample (SNDautovol) or sequence (SNDseqautovol).
 */
void cBankMonitorInstance::StopSound()
{
    if (mFading != 0) {
        return;
    }
    mActive = 0;
    mFading = 1;
    switch (*(int*)this) {
    case MONITOR_BANK:
        SNDSYS_entercritical();
        SNDautovol(mHandle, 25, -1);
        SNDSYS_leavecritical();
        break;
    case MONITOR_MIDI:
        SNDSYS_entercritical();
        SNDseqautovol(mHandle, 25, -1);
        SNDSYS_leavecritical();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_RestartSound);
#ifdef SKIP_ASM
extern "C" int SNDBANK_play(int a, int b, void* desc);
extern "C" int SNDMIDI_play(void* desc, int a, int b, int c);


#define C220_MIN(a, b) ((a) < (b) ? (a) : (b))
#define C220_MAX(a, b) ((a) < (b) ? (b) : (a))


/**
 * Restarts an instance's bank or MIDI sound with fresh play options.
 *
 * Sets mActive (+8) to 1 and mFading (+0x54) to 0. For a bank
 * sound (type 1) or MIDI sound (type 2) it pushes a play-option level on @p opts (mInst + 1): copies mDefault into
 * mCurrent[mInst] and resets that level's options (no position, not static, no callback, pointer, viewport, vanish and
 * radius 0, mDelay {100, 0, 90, 50}, external volume and two-player options off, mMapToMaxVol 127, mCloseOnEnd 1), sets
 * mVolControl to the instance's mVolControl (+0x60), mBaseVol to 0 and the level's volume to 0. Then, inside
 * SNDSYS_entercritical / SNDSYS_leavecritical, it starts the sound from the restart info and stores the handle
 * (mHandle, +4): SNDBANK_play(+0xC, +0x10, options) or SNDMIDI_play(options, +0xC, +0x10, -1). Finally pops the level.
 * Streams (type 3) are left alone. cBankMonitorInstance_CheckActive calls it when a silent sound comes back in range.
 *
 * @param opts  the cBankMonitor whose play-option stack (mDefault, mInst, mCurrent, ...) is used
 */
void cBankMonitorInstance::RestartSound(cBankMonitor* opts)
{
    mActive = 1;
    mFading = 0;
    switch (mMonitorType) {
    case MONITOR_BANK:
        opts->mInst++;
        opts->mCurrent[opts->mInst] = opts->mDefault;
        opts->mPosition[opts->mInst] = 0;
        opts->mPosStatic[opts->mInst] = 0;
        opts->mBaseVol[opts->mInst] = opts->mCurrent[opts->mInst].vol;
        opts->mVolControl[opts->mInst] = 0;
#if RETAIL_VTABLES
        memset((char*)opts + opts->mInst * 8 + 0x40, 0, 8);
#else
        memset(&opts->mCallback[opts->mInst], 0, 8);
#endif /* RETAIL_VTABLES */
        opts->mPtr[opts->mInst] = 0;
        opts->mViewport[opts->mInst] = 0;
        opts->mVanish[opts->mInst] = 0;
        opts->mRadius[opts->mInst] = 0;
        opts->mDelay[opts->mInst].mCount = 0;
        opts->mDelay[opts->mInst].mTime = 100;
        opts->mDelay[opts->mInst].mFeedback = 90;
        opts->mDelay[opts->mInst].mLevel = 50;
        opts->mExternalVol[opts->mInst] = 0;
        opts->mTwoPlayerPan[opts->mInst] = 0;
        opts->mTwoPlayerSide[opts->mInst] = 0;
        opts->mMapToMaxVol[opts->mInst] = 127;
        opts->mCloseOnEnd[opts->mInst] = 1;
        opts->mVolControl[opts->mInst] = mVolControl;
        opts->mBaseVol[opts->mInst] = 0;
        opts->mCurrent[opts->mInst].vol = C220_MAX(C220_MIN(opts->mBaseVol[opts->mInst], 127), 0);
        SNDSYS_entercritical();
        mHandle = SNDBANK_play(mRestartInfo.bank.mBank, mRestartInfo.bank.mPatch,
                                     &opts->mCurrent[opts->mInst]);
        SNDSYS_leavecritical();
        opts->mInst--;
        break;
    case MONITOR_MIDI:
        opts->mInst++;
        opts->mCurrent[opts->mInst] = opts->mDefault;
        opts->mPosition[opts->mInst] = 0;
        opts->mPosStatic[opts->mInst] = 0;
        opts->mBaseVol[opts->mInst] = opts->mCurrent[opts->mInst].vol;
        opts->mVolControl[opts->mInst] = 0;
#if RETAIL_VTABLES
        memset((char*)opts + opts->mInst * 8 + 0x40, 0, 8);
#else
        memset(&opts->mCallback[opts->mInst], 0, 8);
#endif /* RETAIL_VTABLES */
        opts->mPtr[opts->mInst] = 0;
        opts->mViewport[opts->mInst] = 0;
        opts->mVanish[opts->mInst] = 0;
        opts->mRadius[opts->mInst] = 0;
        opts->mDelay[opts->mInst].mCount = 0;
        opts->mDelay[opts->mInst].mTime = 100;
        opts->mDelay[opts->mInst].mFeedback = 90;
        opts->mDelay[opts->mInst].mLevel = 50;
        opts->mExternalVol[opts->mInst] = 0;
        opts->mTwoPlayerPan[opts->mInst] = 0;
        opts->mTwoPlayerSide[opts->mInst] = 0;
        opts->mMapToMaxVol[opts->mInst] = 127;
        opts->mCloseOnEnd[opts->mInst] = 1;
        opts->mVolControl[opts->mInst] = mVolControl;
        opts->mBaseVol[opts->mInst] = 0;
        opts->mCurrent[opts->mInst].vol = C220_MAX(C220_MIN(opts->mBaseVol[opts->mInst], 127), 0);
        SNDSYS_entercritical();
        mHandle = SNDMIDI_play(&opts->mCurrent[opts->mInst], mRestartInfo.bank.mBank,
                                     mRestartInfo.bank.mPatch, -1);
        SNDSYS_leavecritical();
        opts->mInst--;
        break;
    case MONITOR_STREAM:
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_CheckActive);
#ifdef SKIP_ASM
/**
 * Starts or stops an instance's sound as it crosses its audible distance.
 *
 * With no limit (+0x8C == 0) the sound is always active. A playing sound (+0x8 set) farther than the limit is stopped
 * (cBankMonitorInstance_StopSound, returns false); a silent one within it is restarted
 * (cBankMonitorInstance_RestartSound, returns true).
 *
 * @param monitor  the instance's bank monitor, whose play options RestartSound uses
 * @param radius  the current distance (On Tour Radius)
 * @return true while the sound should play
 */
bool cBankMonitorInstance::CheckActive(cBankMonitor* monitor, float radius)
{
    float th = mRadius;
    if (th == 0.0f) {
        return true;
    }
    if (mActive != 0) {
        if (th < radius) {
            StopSound();
            return false;
        }
        return true;
    }
    if (radius < th) {
        this->RestartSound(monitor);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_Update3D);
#ifdef SKIP_ASM
// PORT: the unit declares SNDSTRM_requeststatus(int, int); its second argument is a status buffer here.

/**
 * Updates the 3D audio of an instance: Doppler pitch, position and distance volume.
 *
 * A free instance (type +0x0 is 0) is skipped, and so is a stream (MONITOR_STREAM) when SNDSTRM_requeststatus returns 0
 * or less and the status word is not kSNDREQUEST_Playing. For a positioned instance (+0x68) while the monitor has 3D on
 * (+0x8E4), the distance is the square root of the monitor's virtual slot 6. When the instance is held active (+0x94)
 * or cBankMonitorInstance_CheckActive says so, the Doppler factor (cBankMonitorInstance_Doppler, from the previous
 * distance at +0x5C, when +0x8E0 enables it), azimuth and elevation (cBankMonitorInstance_PosUpdate), pitch
 * (cBankMonitorInstance_PitchUpdate, factor * 4096) and volume (the fixed +0x64 when held, else
 * cBankMonitorInstance_Dist2Vol__FPvi over the range at +0x88, default 30, rescaled by kSNDMaxVol / the maximum at
 * +0x98) are applied; an inactive one gets volume 0. The distance is kept at +0x5C. Otherwise the fixed volume at +0x64
 * is used.
 *
 * Unless the instance is stopping (+0x54), the volume is multiplied by the optional factor at +0x60 and set with
 * cBankMonitorInstance_VolUpdate; a stopping instance whose sound is done (cBankMonitorInstance_DonePlaying) is cleared
 * instead (+0x8 and +0x54 zeroed, handle +0x4 set to -1).
 *
 * @param bm     the bank monitor (On Tour Monitor)
 * @param time   elapsed time (On Tour Time); reused for the Doppler factor
 */
void cBankMonitorInstance::Update3D(cBankMonitor* bm, float time)
{
    if (*(int*)this == 0) {
        return;
    }
    int st[4];
    SNDPLAYOPTS pos;
    int vol = 0;
    if (mMonitorType == MONITOR_STREAM) {
        SNDSYS_entercritical();
        int result = SNDSTRM_requeststatus(mHandle, st);
        SNDSYS_leavecritical();
        if (result <= 0 && st[0] != kSNDREQUEST_Playing) {
            return;
        }
    }
    if (bm->mPositionalEnable != 0 && mPosition != 0) {
        float dist = SqrtF(bm->Calc3DPos(this, &pos));
        if (mExternalVol != 0 || CheckActive(bm, dist) != 0) {
            float prevDist = mLastDist;
            if (prevDist != -1.0f && bm->mDopplerEnable != 0) {
                time = Doppler(prevDist - dist, time);
            } else {
                time = 1.0f;
            }
            PosUpdate(pos.azimuth, pos.elevation);
            PitchUpdate((int)(time * 4096.0f));
            if (mExternalVol != 0) {
                vol = mBaseVol;
            } else {
                float range = mVanish;
                if (range == 0.0f) {
                    vol = Dist2Vol(mBaseVol, dist, 30.0f);
                } else {
                    vol = Dist2Vol(mBaseVol, dist, range);
                }
                int maxVol = mMapToMaxVol;
                if (maxVol != kSNDMaxVol) {
                    vol = vol * 0x7F / maxVol;
                    if (vol > 0x7F) {
                        vol = 0x7F;
                    }
                    if (vol < 0) {
                        vol = 0;
                    }
                }
            }
        }
        if (vol > 0x7F) {
            vol = 0x7F;
        }
        if (vol < 0) {
            vol = 0;
        }
        mLastDist = dist;
    } else {
        vol = mBaseVol;
    }
    if (mFading == 0) {
        float* volControl = mVolControl;
        if (volControl != 0) {
            vol = (int)((float)vol * *volControl);
        }
        VolUpdate(vol);
        return;
    }
    if (DonePlaying() != 0) {
        mActive = 0;
        mFading = 0;
        mHandle = -1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_Pause);
#ifdef SKIP_ASM
/**
 * Pauses an instance's sound.
 *
 * For a non-free instance that is not stopping: sets pitch and volume to 0 and, for a sequence (MONITOR_MIDI), pauses
 * it with SNDseqpause.
 */
void cBankMonitorInstance::Pause()
{
    if (IsFree() == 0 && mFading == 0) {
        PitchUpdate(0);
        VolUpdate(0);
        if (mMonitorType == MONITOR_MIDI) {
            SNDseqpause(mHandle);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_Resume);
#ifdef SKIP_ASM
/**
 * Resumes an instance's sound after a pause.
 *
 * For a non-free instance (cBankMonitorInstance_IsFree) it restores normal pitch (cBankMonitorInstance_PitchUpdate with
 * 0x1000) and, for a MIDI sequence (MONITOR_MIDI), resumes it with SNDseqresume on its handle (+4). The volume that
 * cBankMonitorInstance_Pause set to 0 is not restored here. cBankMonitor_BANKMONITOR_Resume calls it for all 64
 * instances.
 */
void cBankMonitorInstance::Resume()
{
    if (IsFree() == 0) {
        PitchUpdate(0x1000);
        if (mMonitorType == MONITOR_MIDI) {
            SNDseqresume(mHandle);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitorInstance_Fade);
#ifdef SKIP_ASM
/**
 * Fades an instance's sound to a volume level over a duration, or out and stopped for level -1.
 *
 * When @p resetMonitor is set the instance is flagged for release (+0x58, +0x9C). A stopping instance is left alone.
 * Level kFadeStop (-1) marks it stopping; other levels are clamped to 0..127. Samples and sequences ramp over duration
 * * 100 ticks (SNDautovol, SNDseqautovol) or jump at once when the duration is 0 (SNDvol, SNDseqvol); streams are
 * purged when stopping or get the level as base volume.
 *
 * @param n  the target volume 0..127, or kFadeStop to stop (On Tour Level)
 * @param resetMonitor  nonzero to release the instance afterwards (On Tour ResetMonitor)
 * @param duration  the fade time in seconds (On Tour Duration)
 */
void cBankMonitorInstance::Fade(int n, int resetMonitor, float duration)
{
    if (resetMonitor) {
        mCloseStateLocked = 1;
        mCloseOnEnd = 1;
    }
    if (mFading != 0) {
        return;
    }
    if (n == kFadeStop) {
        mFading = 1;
    } else {
        if (n > 127) {
            n = 127;
        }
        if (n < 0) {
            n = 0;
        }
    }
    switch (*(int*)this) {
    case MONITOR_BANK:
        SNDSYS_entercritical();
        if (duration != 0.0f) {
            SNDautovol(mHandle, (int)(duration * 100.0f), n);
        } else {
            SNDvol(mHandle, n);
        }
        SNDSYS_leavecritical();
        break;
    case MONITOR_MIDI:
        SNDSYS_entercritical();
        if (duration != 0.0f) {
            SNDseqautovol(mHandle, (int)(duration * 100.0f), n);
        } else {
            SNDseqvol(mHandle, n);
        }
        SNDSYS_leavecritical();
        break;
    case MONITOR_STREAM:
        if (mFading != 0) {
            mRestartInfo.stream.mStreamID->Purge();
        } else {
            mRestartInfo.stream.mStreamID->SetBaseVolume(n);
        }
        break;
    }
}
#endif

// The cSoundSys-in-cMonitor vtable (only this unit stores it: cMonitor's constructor and destructor); here rather than
// in sound/bankmonitor.h, which would put an undefined reference to it in every includer.
RETAIL_VTABLE_ALIAS("_vt$8cMonitor$9cSoundSys", "cMonitor_cSoundSys_vtbl")

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_cBankMonitor);
#ifdef SKIP_ASM
struct sSndPlayerD9C8;
extern "C" void* cSoundSys_cSoundSys(cSoundSys* self, int a);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

/**
 * Constructs a bank monitor: the cMonitor part and 64 bank-sound instances ("mBankMonitorInstance").
 *
 * In a complete cBankMonitor it also constructs the cSoundSys virtual base at +0x8F0 (g++ 2.95 does that, and the
 * vtable fix-up of a not-in-charge construction, itself). Doppler and positional sound start on and the re-entry
 * count at 0.
 *
 * @param audioMode  the audio mode passed to the cSoundSys base and cMonitor (On Tour audioMode)
 */
cBankMonitor::cBankMonitor(int audioMode) : cSoundSys(audioMode), cMonitor(audioMode)
{
    mReEntry = 0;
    mDopplerEnable = 1;
    mPositionalEnable = 1;
    cBankMonitorInstance** slot = &mBankMonitorInstance;
    *slot = new ("mBankMonitorInstance", 0, 0) cBankMonitorInstance[64];
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", _$_12cBankMonitor);
#ifdef SKIP_ASM
/**
 * Destroys a bank monitor: delete[] destroys its 64 instances (last first) and frees the array, then g++ 2.95
 * destroys the cMonitor part (and the cSoundSys virtual base in a complete object).
 */
cBankMonitor::~cBankMonitor()
{
    delete[] mBankMonitorInstance;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_FindFreeInstance);
#ifdef SKIP_ASM
/**
 * Finds a free bank-sound instance, skipping some free ones.
 *
 * @param n  which free instance to return: 1 for the first (On Tour SkipCount)
 * @return the instance index, or -1 if there are not that many free
 */
int cBankMonitor::FindFreeInstance(int n)
{
    for (int i = 0; i < 64; i++) {
        if (mBankMonitorInstance[i].IsFree() != 0) {
            if (--n == 0) {
                return i;
            }
        }
    }
    return -1;
}
#endif

#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
class cController;
class cBankMonitorInstance;
// Sound callback: a g++ 2.95 pointer to member function (8 bytes), as cSndPlayOpts::OPTS_Callback takes it
// (same type as sound/soundsys).
typedef void (cController::*sSndCallback)(cController*, cBankMonitorInstance*, float);
struct sSndVtSlot {
    short delta;
    short index;
    void* fn;
};

// One entry of cSndPlayOpts' option stack (mCurrent[], 0x18 bytes); byte 0 seeds mBaseVol.
struct sSndOptsRec {
    signed char vol;
    char pad1[3];
    int f4[5];
};
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_Create);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void bxLogPrint(const char* fmt, ...);
extern char str_WARNING_Out_of_BankMonitor_instances[];

// cSndPlayOpts::OPTS_GetCallback (prototype name; out-of-line copy in bx is cSndPlayOpts_OPTS_GetCallback)
static inline tSndCallback OPTS_GetCallback_Create(cBankMonitor* monitor)
{
    return monitor->mCallback[monitor->mInst];
}

static inline void setCallback_Create(cBankMonitorInstance* instance, tSndCallback callback)
{
    instance->mCallback = callback;
}

/**
 * Starts monitoring a playing sound in a free bank monitor voice, using the current play options.
 *
 * The voice is reset (cBankMonitorInstance_Reset) and gets the handle, kind and volume, plus the current option slot's
 * target position, callback and other settings; the target is copied into the voice when the options ask for that. With
 * no free voice it logs "Out of BankMonitor instances" and releases the handle with SNDstop() (MONITOR_BANK) or
 * SNDseqstop() (MONITOR_MIDI). The re-entry counter mReEntry is raised for the duration.
 *
 * @param id    the sound handle; negative marks the voice invalid
 * @param vol   the volume to store
 * @param kind  the kind of sound, 1 or 2 (which release call is used on failure)
 * @return the voice, or 0 when no voice was free
 */
cBankMonitorInstance* cBankMonitor::BANKMONITOR_Create(int id, int vol, eMonitorType kind)
{
    cBankMonitorInstance* instance = 0;
    mReEntry++;
    int idx = FindFreeInstance(mReEntry);
    if (idx >= 0) {
        instance = &mBankMonitorInstance[idx];
        instance->Reset();
        instance->mMonitorType = kind;
        instance->mHandle = id;
        instance->mVolControl = mVolControl[mInst];
        instance->mBaseVol = vol;
        instance->mPosition = mPosition[mInst];
        setCallback_Create(instance, OPTS_GetCallback_Create(this));
        instance->mPtr = mPtr[mInst];
        instance->mViewport = mViewport[mInst];
        if (mPosStatic[mInst] != 0) {
            instance->mConstPos = *instance->mPosition;
            instance->mPosition = &instance->mConstPos;
        }
        instance->mVanish = mVanish[mInst];
        instance->mRadius = mRadius[mInst];
        instance->mExternalVol = mExternalVol[mInst];
        instance->mMapToMaxVol = mMapToMaxVol[mInst];
        int closeOnEnd = mCloseOnEnd[mInst];
        if (instance->mCloseStateLocked == 0)
            instance->mCloseOnEnd = closeOnEnd;
        instance->mVolMultiplier = -1.0f;
        instance->mTwoPlayerPan = mTwoPlayerPan[mInst];
        instance->mTwoPlayerSide = mTwoPlayerSide[mInst];
        if (mPosition[mInst] != 0)
            instance->SetLastDistance(this);
        instance->mActive = id >= 0;
    } else {
        bxLogPrint(str_WARNING_Out_of_BankMonitor_instances);
        switch (kind) {
        case MONITOR_BANK:
            SNDstop(id);
            break;
        case MONITOR_MIDI:
            SNDseqstop(id);
            break;
        }
    }
    mReEntry--;
    return instance;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_Pause);
#ifdef SKIP_ASM
/**
 * Pauses every bank-sound instance and marks the monitor paused (+0x8E8).
 */
void cBankMonitor::BANKMONITOR_Pause()
{
    mBankMonitorPaused = 1;
    for (int i = 0; i < 64; i++) {
        mBankMonitorInstance[i].Pause();
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_Resume);
#ifdef SKIP_ASM
/**
 * Resumes every bank-sound instance and clears the monitor's paused flag (+0x8E8).
 */
void cBankMonitor::BANKMONITOR_Resume()
{
    for (int i = 0; i < 64; i++) {
        mBankMonitorInstance[i].Resume();
    }
    mBankMonitorPaused = 0;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_FadeOut);
#ifdef SKIP_ASM
extern "C" void* cBankMonitor_BANKMONITOR_GetHandle(cBankMonitor* self, int idx, int a2);

/**
 * Fades out one playing bank sound: cBankMonitorInstance::Fade(@p FadeTime, -1, 0) on the voice that
 * cBankMonitor_BANKMONITOR_GetHandle finds, when there is one.
 *
 * @param idx  the sound's handle (On Tour int Handle)
 * @param type  passed to GetHandle (On Tour eMonitorType type)
 * @param FadeTime  the fade time (On Tour float FadeTime)
 */
void cBankMonitor::BANKMONITOR_FadeOut(int idx, int type, float FadeTime)
{
    cBankMonitorInstance* voice = BANKMONITOR_GetHandle(idx, type);
    if (voice != 0) {
        voice->Fade(-1, 0, FadeTime);
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_Destroy);
#ifdef SKIP_ASM
/**
 * Destroys one bank-sound instance (cBankMonitorInstance_Reset).
 *
 * @param i  the instance index (On Tour Index)
 */
void cBankMonitor::BANKMONITOR_Destroy(int i)
{
    mBankMonitorInstance[i].Reset();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_DestroyAll);
#ifdef SKIP_ASM
/**
 * Destroys all 64 of the bank monitor's monitored sounds (cBankMonitor_BANKMONITOR_Destroy on each index).
 *
 * cBankMonitor's virtual slot 2 (cBankMonitor_vtbl). A cSSXAudio method in sound/ssxAudio.cpp calls it on the shared
 * cBankManager's monitor (+0x1D8).
 */
void cBankMonitor::BANKMONITOR_DestroyAll()
{
    int i;
    for (i = 0; i < 64; i++) {
        BANKMONITOR_Destroy(i);
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_DestroyAll1);
#ifdef SKIP_ASM
static inline int callbackMatches(cBankMonitorInstance* e, tSndCallback k)
{
    return k == e->mCallback;
}

/**
 * Resets every monitored sound whose callback is the given pointer to member function.
 *
 * Walks the 64 cBankMonitorInstance records (mBankMonitorInstance, 0xC0 each) and calls cBankMonitorInstance_Reset on
 * each one whose callback (mCallback, a g++ 2.95 pointer to member: delta, index, then the function or vtable offset)
 * matches key: same index, and the same vtable offset (virtual) or the same function word.
 *
 * cBankMonitor's virtual slot 3 (cBankMonitor_vtbl).
 *
 * @param key  the callback to match (8-byte pointer to member function)
 */
void cBankMonitor::BANKMONITOR_DestroyAll1(tSndCallback key)
{
    for (int i = 0; i < 64; i++) {
        if (callbackMatches(&mBankMonitorInstance[i], key)) {
            mBankMonitorInstance[i].Reset();
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_DestroyAllWithPtr);
#ifdef SKIP_ASM
/**
 * Destroys every bank-sound instance whose owner pointer (+0x80, On Tour mPtr) matches.
 *
 * @param Ptr  the owner pointer to match (On Tour Ptr)
 */
void cBankMonitor::BANKMONITOR_DestroyAllWithPtr(void* Ptr)
{
    for (int i = 0; i < 64; i++) {
        if (mBankMonitorInstance[i].mPtr == Ptr) {
            mBankMonitorInstance[i].Reset();
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_GetHandle);
#ifdef SKIP_ASM
/**
 * Finds the active bank-sound instance with a given handle and monitor type.
 *
 * @param idx  the sound handle (+0x4, On Tour Handle)
 * @param key  the monitor type (+0x0; On Tour eMonitorType: 1 bank, 2 MIDI, 3 stream)
 * @return the instance, or 0 if none matches
 */
cBankMonitorInstance* cBankMonitor::BANKMONITOR_GetHandle(int idx, int key)
{
    for (int i = 0; i < 64; i++) {
        if (mBankMonitorInstance[i].IsFree() == 0
            && mBankMonitorInstance[i].mMonitorType == key
            && mBankMonitorInstance[i].mHandle == idx) {
            return &mBankMonitorInstance[i];
        }
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_StopHandle);
#ifdef SKIP_ASM
/**
 * Stops the bank sound with a given handle and type, at once or with a fade.
 *
 * The names of the last two parameters are swapped against their use (On Tour: Handle, float FadeTime, type).
 *
 * @param idx       the sound handle
 * @param type  despite its name, the monitor type passed to GetHandle
 * @param FadeTime      despite its name, the fade time; 0 stops the sound at once
 */
void cBankMonitor::BANKMONITOR_StopHandle(int idx, int type, float FadeTime)
{
    cBankMonitorInstance* voice = BANKMONITOR_GetHandle(idx, type);
    if (voice != 0) {
        if (FadeTime != 0.0f) {
            voice->Fade(-1, 1, FadeTime);
        } else {
            voice->Reset();
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_StopBank);
#ifdef SKIP_ASM
// PORT: same ABI as the unit's cBankMonitorInstance_Fade(void*, int, int, float); the float is
// the 2nd parameter in the original, which orders the argument moves.
// The host passes the arguments in the definition's order.
#ifdef HOST
static inline void cBankMonitorInstance_Fade_f(void* voice, float v, int a, int b)
{
    ((cBankMonitorInstance*)voice)->Fade(a, b, v);
}
#else
void cBankMonitorInstance_Fade_f(void* voice, float v, int a, int b) __asm__("cBankMonitorInstance_Fade");
#endif /* HOST */


/**
 * Stops every playing sound of one bank, at once or with a fade.
 *
 * Only active bank instances (MONITOR_BANK) whose bank id (+0xC) matches are stopped.
 *
 * @param id  the bank's handle (On Tour BankHandle)
 * @param FadeTime   fade time; 0 stops at once (On Tour FadeTime)
 */
void cBankMonitor::BANKMONITOR_StopBank(int id, float FadeTime)
{
    for (int i = 0; i < 64; i++) {
        if (mBankMonitorInstance[i].IsFree() == 0) {
            // PORT: pointer arithmetic through int
            cBankMonitorInstance* instance = (cBankMonitorInstance*)(i * 0xC0 + (int)mBankMonitorInstance);
            if (instance->mMonitorType == MONITOR_BANK && instance->mRestartInfo.bank.mBank == id) {
                if (FadeTime != 0.0f) {
                    cBankMonitorInstance_Fade_f(instance, FadeTime, -1, 1);
                } else {
                    instance->Reset();
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_Active);
#ifdef SKIP_ASM
/**
 * Counts the bank monitor's busy instances (of 64, 0xC0 bytes each) whose active word is set.
 *
 * @return the number of active instances
 */
int cBankMonitor::BANKMONITOR_Active()
{
    int count = 0;
    for (int i = 0; i < 64; i++) {
        if (mBankMonitorInstance[i].IsFree() == 0) {
            // PORT: pointer arithmetic through int
            cBankMonitorInstance* instance = (cBankMonitorInstance*)(i * 0xC0 + (int)mBankMonitorInstance);
            if (instance->mActive != 0) {
                count++;
            }
        }
    }
    return count;
}
#endif
//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_Used);
#ifdef SKIP_ASM
/**
 * Counts the bank monitor's busy instances (of 64): those cBankMonitorInstance::IsFree reports in use.
 *
 * @return the number of instances in use
 */
int cBankMonitor::BANKMONITOR_Used()
{
    int count = 0;
    for (int i = 0; i < 64; i++) {
        if (mBankMonitorInstance[i].IsFree() == 0) {
            count++;
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("sound/bankmonitor", cBankMonitor_BANKMONITOR_CameraChange);
#ifdef SKIP_ASM
/**
 * Forgets every instance's last listener distance (+0x5C = -1) after a camera cut, so no Doppler jump is
 * heard.
 */
void cBankMonitor::BANKMONITOR_CameraChange()
{
    for (int i = 0; i < 64; i++) {
        mBankMonitorInstance[i].mLastDist = -1.0f;
    }
}
#endif
