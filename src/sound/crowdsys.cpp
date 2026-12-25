#include "common.h"
#include "bx/math3d.h"
#include "ealib/snd.h"
#include "sound/bankmonitor.h"
#include "sound/bankmanager.h"
#include "sound/soundsys.h"
#include "sound/streamsys.h"
#include "main/game.h"
#include "sound/ps2soundman.h"
#include "sound/crowdsys.h"
#include "sound/midisys.h"
#include "sound/fileparser.h"
#include "sound/banksys.h"
#include "sound/ssxaudio.h"
#include "be/beintoption.h"
#include "be/beintnewrace.h"
#include "scripter/ssxscriptengine.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "object/instancenode.h"
#include "be/beintaggression.h"
#include "be/beintplayer.h"
#include "replay/replay.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "libc.h"

#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("sound/crowdsys", __15tCrowdEventData);
#ifdef SKIP_ASM
/**
 * Constructs a crowd sample list: no samples, all 5 pointers cleared.
 *
 * cCrowdSys_cCrowdSys runs it for the TRICK, FALL and ANTICIPATE lists of each of the 3 intensities.
 */
tCrowdEventData::tCrowdEventData()
{
    int i;
    mNumEventData = 0;
    for (i = 4; i >= 0; i--) {
        mpData[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", _$_15tCrowdEventData);
#ifdef SKIP_ASM
extern "C" void FreeSamples__15tCrowdEventData(tCrowdEventData*);

/**
 * Destroys a crowd sample list: frees its samples (tCrowdEventData::FreeSamples) and, with bit 0 of g++'s delete flag, the list itself.
 *
 * _$_9cCrowdSys runs it for each list.
 */
tCrowdEventData::~tCrowdEventData()
{
    FreeSamples();
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", LoadSample__15tCrowdEventDataPCci);
#ifdef SKIP_ASM
extern "C" void* FILE_loadz(const char* name, int flags);

/**
 * Loads one crowd sample file (FILE_loadz) into the next free slot of a sample list; returns whether it was added.
 *
 * A full list (5 samples) or a failed load returns false. cCrowdSys::ReadSection calls it for the TRICK, FALL and ANTICIPATE
 * entries of crowd.inf.
 *
 * @param name  the file name
 * @param flags  the FILE_loadz flags (0)
 * @return true when the sample was added, else false
 */
bool tCrowdEventData::LoadSample(const char* name, int flags)
{
    if (mNumEventData >= 5 ||
        (mpData[mNumEventData] = FILE_loadz(name, flags), mpData[mNumEventData] == 0)) {
        return false;
    }
    mNumEventData++;
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", GetRandomSample__15tCrowdEventData);
#ifdef SKIP_ASM
void* tCrowdEventData::GetRandomSample()
{
    if (mNumEventData == 0) {
        return 0;
    }
    return mpData[BXrand() % (unsigned int)mNumEventData];
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", FreeSamples__15tCrowdEventData);
#ifdef SKIP_ASM
/**
 * Frees every sample of a crowd sample list (cMemMan_free) and empties it.
 */
void tCrowdEventData::FreeSamples()
{
    tCrowdEventData* list = this;
    for (int i = 0; i < list->mNumEventData; i++) {
        if (list->mpData[i] != 0) {
            cMemMan_free(list->mpData[i]);
        }
        list->mpData[i] = 0;
    }
    list->mNumEventData = 0;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", __14cCrowdInstance);
#ifdef SKIP_ASM
cCrowdInstance::cCrowdInstance()
    : mViewPort(-1), mCrowdPos(0.0f, 0.0f, 0.0f, 0.0f), mNumCrowdObjects(0), mCrowdBank(-1), mNumCrowdAmbience(0),
      mCheerHandle(-1), mLoudness(0), mpVolControl(0), mCheerState(kCheer_None),
      mAmbientCheerIntensity(keCrowdIntensity_Num), mCheerTimeLeft(0.0f), mCurrentCheer(0)
{
    for (int i = 0; i < 15; i++) {
        mCrowdObjectsInfo[i].pCrowdObjectPos = 0;
        mCrowdObjectsInfo[i].loudness = 0;
        mCrowdObjectsInfo[i].pInfo = 0;
    }
    for (int i = 0; i < 3; i++) {
        mCrowdAmbientInfo[i].index = i;
        mCrowdAmbientInfo[i].sampleID = -1;
        mCrowdAmbientInfo[i].handle = -1;
        mCrowdAmbientInfo[i].numObjects = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", _$_14cCrowdInstance);
#ifdef SKIP_ASM
extern "C" void StopCheer__14cCrowdInstance(cCrowdInstance* self);
extern "C" void RemoveAllObjects__14cCrowdInstancef(cCrowdInstance* self, float v);

/**
 * Destroys a crowd instance: stops its cheer (cCrowdInstance::StopCheer), removes all its crowd objects (cCrowdInstance::RemoveAllObjects(self, 0))
 * and, with bit 0 of g++'s delete flag, deletes it.
 *
 * cCrowdSys::Shutdown runs it on each element of the "CrowdInstances" array, from the last one down.
 */
cCrowdInstance::~cCrowdInstance()
{
    StopCheer();
    RemoveAllObjects(0.0f);
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", Update__14cCrowdInstance);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// EA's vector has an index for this; retail's code shows it.
static inline float& At(t4Vector& v, int i)
{
    return (&v.x)[i];
}

// A crowd is one sound where its objects are, not one for each: it plays at the mean of their places, the louder the
// nearer to it, at the loudest one's volume and a quarter of every other's. So do its up to three kinds of ambience
// when it has more than one. A cheer plays on top, and while a rider builds up a trick, the crowd's anticipation.
void cCrowdInstance::Update()
{
    if (mNumCrowdObjects == 0) {
        return;
    }
    int slot = 0;
    int others = 0;
    t4Vector mean;
    At(mean, 0) = 0;
    At(mean, 1) = 0;
    At(mean, 2) = 0;
    At(mean, 3) = 0;
    t4Vector ambienceMean[3];
    int ambienceLoudest[3];
    int ambienceOthers[3];
    int i;
    for (i = 0; i < 3; i++) {
        At(ambienceMean[i], 0) = 0;
        At(ambienceMean[i], 1) = 0;
        At(ambienceMean[i], 2) = 0;
        At(ambienceMean[i], 3) = 0;
        ambienceLoudest[i] = 0;
        ambienceOthers[i] = 0;
    }
    tCrowdObjectInfo* object;
    tCrowdAmbientInfo* ambience;
    do {
        object = &mCrowdObjectsInfo[slot];
        ambience = object->pInfo;
        slot++;
        if (object->pCrowdObjectPos != 0) {
            break;
        }
    } while (slot < 15);
    mean = *object->pCrowdObjectPos;
    int loudness = object->loudness;
    ambienceMean[ambience->index] = mean;
    ambienceLoudest[ambience->index] = object->loudness;
    for (i = 1; i < mNumCrowdObjects; i++) {
        do {
            object = &mCrowdObjectsInfo[slot];
            ambience = object->pInfo;
            slot++;
            if (object->pCrowdObjectPos != 0) {
                break;
            }
        } while (slot < 15);
        float weight = (float)object->loudness / (float)(loudness + object->loudness);
        At(mean, 0) += (object->pCrowdObjectPos->x - At(mean, 0)) * weight;
        At(mean, 1) += (object->pCrowdObjectPos->y - At(mean, 1)) * weight;
        At(mean, 2) += (object->pCrowdObjectPos->z - At(mean, 2)) * weight;
        if (loudness < object->loudness) {
            others += loudness >> 2;
            loudness = object->loudness;
        } else {
            others += object->loudness >> 2;
        }
        if (mNumCrowdAmbience >= 2) {
            weight = (float)object->loudness / (float)(ambienceLoudest[ambience->index] + object->loudness);
            At(ambienceMean[ambience->index], 0)
                += (object->pCrowdObjectPos->x - At(ambienceMean[ambience->index], 0)) * weight;
            At(ambienceMean[ambience->index], 1)
                += (object->pCrowdObjectPos->y - At(ambienceMean[ambience->index], 1)) * weight;
            At(ambienceMean[ambience->index], 2)
                += (object->pCrowdObjectPos->z - At(ambienceMean[ambience->index], 2)) * weight;
            if (ambienceLoudest[ambience->index] < object->loudness) {
                ambienceOthers[ambience->index] += ambienceLoudest[ambience->index] >> 2;
                ambienceLoudest[ambience->index] = object->loudness;
            } else {
                ambienceOthers[ambience->index] += object->loudness >> 2;
            }
        }
    }
    loudness += others;
    if (mNumCrowdAmbience == 1) {
        if (ambience->handle >= 0) {
            ambience->averagePos = mean;
            cBankMonitorInstance* sound = gpCrowdSys->BANKMONITOR_GetHandle(ambience->handle, MONITOR_BANK);
            if (sound == 0) {
                gpCrowdSys->SFX_Begin(mCrowdBank, ambience->sampleID);
                gpCrowdSys->OPTS_Position(&ambience->averagePos);
                gpCrowdSys->OPTS_Vol(loudness);
                gpCrowdSys->OPTS_VolControl(mpVolControl);
                gpCrowdSys->OPTS_ExternalVol(true);
                gpCrowdSys->OPTS_Callback(&cCrowdSys::LoopPitchCallback);
                gpCrowdSys->OPTS_Ptr(this);
                gpCrowdSys->OPTS_CloseOnEnd(false);
                gpCrowdSys->OPTS_Viewport(mViewPort);
                ambience->handle = gpCrowdSys->SFX_End();
            } else {
                sound->mBaseVol = loudness;
            }
        }
    } else {
        for (i = 0; i < 3; i++) {
            ambience = &mCrowdAmbientInfo[i];
            if (ambience->numObjects != 0 && ambience->handle >= 0) {
                ambience->averagePos = ambienceMean[ambience->index];
                cBankMonitorInstance* sound = gpCrowdSys->BANKMONITOR_GetHandle(ambience->handle, MONITOR_BANK);
                if (sound == 0) {
                    gpCrowdSys->SFX_Begin(mCrowdBank, ambience->sampleID);
                    gpCrowdSys->OPTS_Position(&ambience->averagePos);
                    gpCrowdSys->OPTS_Vol(ambienceLoudest[ambience->index] + ambienceOthers[ambience->index]);
                    gpCrowdSys->OPTS_VolControl(mpVolControl);
                    gpCrowdSys->OPTS_ExternalVol(true);
                    gpCrowdSys->OPTS_Viewport(mViewPort);
                    gpCrowdSys->OPTS_Callback(&cCrowdSys::LoopPitchCallback);
                    gpCrowdSys->OPTS_Ptr(this);
                    gpCrowdSys->OPTS_CloseOnEnd(false);
                    ambience->handle = gpCrowdSys->SFX_End();
                } else {
                    sound->mBaseVol = ambienceLoudest[ambience->index] + ambienceOthers[ambience->index];
                }
            }
        }
    }
    int pitchScale = 0x1000;
    int volumeScale = 0x1000;
    if (mCheerState != kCheer_None) {
        int intensity = gpCrowdSys->GetTrickPowerLevel(mViewPort, &pitchScale, &volumeScale);
        if (intensity == 1 || intensity == 2) {
            mCurrentCheer = intensity;
        }
        if (mCheerState == kCheer_Requested && intensity != keCrowdIntensity_Num) {
            StopCheer();
            void* sample = gpCrowdSys->mCrowdData[intensity].mAnticipate.GetRandomSample();
            if (sample != 0) {
                gpCrowdSys->MIDI_Begin(mCrowdBank, sample);
                gpCrowdSys->OPTS_Position(&mCrowdPos);
                gpCrowdSys->OPTS_Vol(loudness * volumeScale >> 12);
                gpCrowdSys->OPTS_VolControl(mpVolControl);
                gpCrowdSys->OPTS_ExternalVol(true);
                gpCrowdSys->OPTS_Viewport(mViewPort);
                mCheerHandle = gpCrowdSys->MIDI_End();
                if (mCheerHandle >= 0) {
                    mCheerState = kCheer_Playing;
                }
            }
        }
    }
    if (mCheerHandle >= 0) {
        cBankMonitorInstance* sound = gpCrowdSys->BANKMONITOR_GetHandle(mCheerHandle, MONITOR_MIDI);
        if (sound == 0) {
            StopCheer();
            mCurrentCheer = 0;
        } else {
            int cheerVolume = loudness;
            if (mCheerState == kCheer_Playing) {
                sound->PitchUpdate(pitchScale);
                cheerVolume = loudness * volumeScale >> 12;
            }
            sound->mBaseVol = cheerVolume;
        }
    }
    mLoudness = loudness;
    mCrowdPos = mean;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", SetObjectLoudness__14cCrowdInstanceii);
#ifdef SKIP_ASM
/**
 * Sets the loudness of one crowd object of a crowd instance, when that slot is in use.
 *
 * cCrowdSys::SetObjectLoudness calls it for a world trigger's crowd.
 *
 * @param i  the crowd object slot, or a negative value for none
 * @param newValue  the loudness, 0..127
 */
void cCrowdInstance::SetObjectLoudness(int i, int newValue)
{
    if (i >= 0) {
        if (mCrowdObjectsInfo[i].pCrowdObjectPos) {
            mCrowdObjectsInfo[i].loudness = newValue;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", AddObject__14cCrowdInstanceP12cBankMonitori);
#ifdef SKIP_ASM
// Adds an object to the crowd, as the sound options describe it, with the ambience it makes. The first object gives the
// crowd its view and volume control; the first one of an ambience starts that loop.
int cCrowdInstance::AddObject(cBankMonitor* opts, int ambientPatch)
{
    int handle = -1;
    if (mNumCrowdObjects >= 15 || opts->OPTS_GetPos() == 0) {
        return -1;
    }
    tCrowdObjectInfo* object = 0;
    int i;
    for (i = 0; i < 15; i++) {
        if (object == 0 && mCrowdObjectsInfo[i].pCrowdObjectPos == 0) {
            object = &mCrowdObjectsInfo[i];
            handle = i;
        }
    }
    mNumCrowdObjects++;
    object->pCrowdObjectPos = opts->OPTS_GetPos();
    object->loudness = opts->OPTS_GetVol();
    for (i = 0; i < 3; i++) {
        if (mCrowdAmbientInfo[i].sampleID == ambientPatch) {
            mCrowdAmbientInfo[i].numObjects++;
            object->pInfo = &mCrowdAmbientInfo[i];
            break;
        }
    }
    if (mNumCrowdObjects == 1) {
        mViewPort = opts->OPTS_GetViewport();
        mpVolControl = opts->OPTS_GetVolControl();
        mCrowdPos = *object->pCrowdObjectPos;
    }
    if (object->pInfo == 0) {
        for (int free = 0; free < 3; free++) {
            if (mCrowdAmbientInfo[free].numObjects == 0) {
                object->pInfo = &mCrowdAmbientInfo[free];
                mCrowdAmbientInfo[free].sampleID = ambientPatch;
                mCrowdAmbientInfo[free].numObjects++;
                mNumCrowdAmbience++;
                break;
            }
        }
        object->pInfo->averagePos = *object->pCrowdObjectPos;
        gpCrowdSys->SFX_Begin(mCrowdBank, ambientPatch);
        gpCrowdSys->OPTS_Position(&object->pInfo->averagePos);
        gpCrowdSys->OPTS_Vol(object->loudness);
        gpCrowdSys->OPTS_VolControl(mpVolControl);
        gpCrowdSys->OPTS_ExternalVol(true);
        gpCrowdSys->OPTS_Viewport(mViewPort);
        gpCrowdSys->OPTS_Callback(&cCrowdSys::LoopPitchCallback);
        gpCrowdSys->OPTS_Ptr(this);
        gpCrowdSys->OPTS_CloseOnEnd(false);
        object->pInfo->handle = gpCrowdSys->SFX_End();
    }
    return handle;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", RemoveObject__14cCrowdInstanceif);
#ifdef SKIP_ASM
/**
 * Removes a crowd object from a crowd instance, stopping its ambient loop when no object feeds it any more.
 *
 * Does nothing for a negative or unused slot. The slot is freed and its loop's numObjects drops; at 0 the loop's voice
 * is stopped (mode 1 with @p fade), its sampleID and handle reset to -1, mCurrentCheer cleared and mNumCrowdAmbience
 * lowered. When the last object goes, the cheer time mCheerTimeLeft is capped at 0.25, the cheer voice is stopped (only
 * when
 * @p fade is 0) and forgotten, a playing anticipation (state 2) drops back to 1, and mLoudness and mViewPort are reset.
 * cCrowdInstance::RemoveAllObjects and cCrowdSys::RemoveObject call it.
 *
 * @param idx  the crowd object slot
 * @param fade  the fade time for the loop's voice
 */
void cCrowdInstance::RemoveObject(int idx, float fade)
{
    if (idx < 0) return;
    if (mCrowdObjectsInfo[idx].pCrowdObjectPos == 0) return;
    tCrowdAmbientInfo* ambientInfo = mCrowdObjectsInfo[idx].pInfo;
    mNumCrowdObjects--;
    mCrowdObjectsInfo[idx].pCrowdObjectPos = 0;
    mCrowdObjectsInfo[idx].pInfo = 0;
    if (--ambientInfo->numObjects == 0) {
        if (ambientInfo->handle >= 0) {
            gpCrowdSys->BANKMONITOR_StopHandle(ambientInfo->handle, 1, fade);
        }
        ambientInfo->handle = -1;
        ambientInfo->sampleID = -1;
        mCurrentCheer = 0;
        mNumCrowdAmbience--;
    }
    if (mNumCrowdObjects != 0) return;
    if (mCheerTimeLeft > 0.25f) mCheerTimeLeft = 0.25f;
    if (mCheerHandle >= 0) {
        if (fade == 0.0f) {
            gpCrowdSys->BANKMONITOR_StopHandle(mCheerHandle, 2, fade);
        }
        mCheerHandle = -1;
        if (mCheerState == 2) mCheerState = 1;
    }
    mLoudness = 0;
    mViewPort = -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", RemoveAllObjects__14cCrowdInstancef);
#ifdef SKIP_ASM
/**
 * Removes every crowd object of a crowd instance (cCrowdInstance::RemoveObject on each used slot) with the given fade.
 *
 * @param fade  the fade time for the ambient loops
 */
void cCrowdInstance::RemoveAllObjects(float fade)
{
    for (int i = 0; i < 15; i++) {
        if (mCrowdObjectsInfo[i].pCrowdObjectPos != 0) {
            RemoveObject(i, fade);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", PlayTrickCheer__14cCrowdInstancei);
#ifdef SKIP_ASM
void cCrowdInstance::PlayTrickCheer(int intensity)
{
    StopCheer();
    if (mNumCrowdObjects == 0) {
        return;
    }
    tCrowdData* data = gpCrowdSys->CROWD_GetData(intensity);
    mAmbientCheerIntensity = intensity;
    mCheerTimeLeft = data->mAttack + data->mDecay;
    void* sample = data->mTrick.GetRandomSample();
    if (sample == 0) {
        return;
    }
    gpCrowdSys->MIDI_Begin(mCrowdBank, sample);
    gpCrowdSys->OPTS_Position(&mCrowdPos);
    gpCrowdSys->OPTS_Vol(mLoudness);
    gpCrowdSys->OPTS_VolControl(mpVolControl);
    gpCrowdSys->OPTS_ExternalVol(true);
    gpCrowdSys->OPTS_Viewport(mViewPort);
    mCheerHandle = gpCrowdSys->MIDI_End();
    mCurrentCheer = intensity + 1;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", PlayFallCheer__14cCrowdInstancei);
#ifdef SKIP_ASM
void cCrowdInstance::PlayFallCheer(int intensity)
{
    StopCheer();
    if (mNumCrowdObjects == 0) {
        return;
    }
    tCrowdData* data = gpCrowdSys->CROWD_GetData(intensity);
    mAmbientCheerIntensity = intensity;
    mCheerTimeLeft = data->mAttack + data->mDecay;
    void* sample = data->mFall.GetRandomSample();
    if (sample == 0) {
        return;
    }
    gpCrowdSys->MIDI_Begin(mCrowdBank, sample);
    gpCrowdSys->OPTS_Position(&mCrowdPos);
    gpCrowdSys->OPTS_Vol(mLoudness);
    gpCrowdSys->OPTS_VolControl(mpVolControl);
    gpCrowdSys->OPTS_ExternalVol(true);
    gpCrowdSys->OPTS_Viewport(mViewPort);
    mCheerHandle = gpCrowdSys->MIDI_End();
    mCurrentCheer = ~intensity;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", RequestAnticipation__14cCrowdInstance);
#ifdef SKIP_ASM
/**
 * Asks a crowd instance for an anticipation cheer: the cheer state mCheerState goes from 0 to 1 (cCrowdInstance::Update starts
 * it).
 */
void cCrowdInstance::RequestAnticipation()
{
    if (mCheerState == 0) {
        mCheerState = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", CancelAnticipation__14cCrowdInstance);
#ifdef SKIP_ASM
/**
 * Cancels a crowd instance's anticipation: stops the cheer when one is playing (state 2) and sets the state to 0.
 */
void cCrowdInstance::CancelAnticipation()
{
    if (mCheerState == 2) {
        StopCheer();
    }
    mCheerState = 0;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", StopCheer__14cCrowdInstance);
#ifdef SKIP_ASM
/**
 * Stops a crowd instance's cheer: caps the cheer time mCheerTimeLeft at 0.25, clears the state and stops the voice
 * mCheerHandle.
 *
 * The voice is stopped with cBankMonitor_BANKMONITOR_StopHandle (mode 2, fade 0) and mCheerHandle reset to -1.
 */
void cCrowdInstance::StopCheer()
{
    float lim = 0.25f;
    if (lim < mCheerTimeLeft) {
        mCheerTimeLeft = lim;
    }
    mCheerState = 0;
    if (mCheerHandle >= 0) {
        gpCrowdSys->BANKMONITOR_StopHandle(mCheerHandle, 2, 0.0f);
        mCheerHandle = -1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", UpdateLoopPitch__14cCrowdInstanceP20cBankMonitorInstancef);
#ifdef SKIP_ASM
/**
 * Bends the pitch of a crowd ambient loop over a cheer's attack and decay, or resets the monitor once the voice is
 * gone.
 *
 * A voice handle (+4) below 0 resets the instance (cBankMonitorInstance::Reset). Otherwise, while the cheer time
 * mCheerTimeLeft is above 0 it is lowered by @p dt and the pitch bend (SNDpitchbend, in a sound-driver critical
 * section) is set from the intensity's tCrowdData: rising to 0x40 + mMaxBend during mAttack, then falling back to 0x40
 * over mDecay. cCrowdSys::LoopPitchCallback (the loops' callback) calls it.
 *
 * @param obj  the voice's monitor instance (cBankMonitorInstance)
 * @param dt  the elapsed time
 */
void cCrowdInstance::UpdateLoopPitch(cBankMonitorInstance* obj, float dt)
{
    if (obj->mHandle < 0) {
        obj->Reset();
        return;
    }
    float timeLeft = mCheerTimeLeft;
    if (!(timeLeft <= 0.0f)) {
        int idx = mAmbientCheerIntensity;
        cCrowdSys* base = gpCrowdSys;
        float rem = timeLeft - dt;
        mCheerTimeLeft = rem;
        tCrowdData* crowdData = &base->mCrowdData[idx];
        float decayTime = crowdData->mDecay;
        int vol = 0x40;
        if (decayTime < rem) {
            float bendOffset = crowdData->mMaxBend * (crowdData->mAttack - (rem - decayTime)) / crowdData->mAttack;
            vol = (int)bendOffset + 0x40;
        } else if (rem > 0.0f) {
            float bendOffset = crowdData->mMaxBend * rem / decayTime;
            vol = (int)bendOffset + 0x40;
        }
        SNDSYS_entercritical();
        SNDpitchbend(obj->mHandle, vol);
        SNDSYS_leavecritical();
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdSys_cCrowdSys);
#ifdef SKIP_ASM
/**
 * Constructs the crowd sound system.
 *
 * Builds the cMidiSys base (and, in a complete cCrowdSys, the virtual bases cSoundSys at +0x118 and cBankManager at
 * +0x120: g++ 2.95 does that and the vtable fix-up itself), starts with no crowd instances, constructs the three
 * tCrowdData sample lists (mCrowdData) and stores itself in gpCrowdSys.
 *
 * @param count       maximum number of banks (On Tour MaxBanks of the base constructors)
 * @param maxStreams  not used
 * @param audioMode   the audio mode (On Tour eSOUNDDEF_MODE), passed to the base constructors
 */
cCrowdSys::cCrowdSys(int count, int maxStreams, int audioMode)
    : cSoundSys(audioMode), cBankManager(count, audioMode), cMidiSys(count, audioMode), mNumInstances(0),
      mpCrowdInstances(0)
{
    gpCrowdSys = this;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", _$_9cCrowdSys);
#ifdef SKIP_ASM
/**
 * Destroys the crowd sound system: releases the crowd instances and sample banks (Shutdown) and clears gpCrowdSys.
 *
 * g++ 2.95 then destroys the three tCrowdData sample lists in reverse order (tCrowdEventData::~tCrowdEventData), runs
 * the cMidiSys base destructor and, for a complete object, destroys the virtual bases (cBankManager, cSoundSys).
 */
cCrowdSys::~cCrowdSys()
{
    Shutdown();
    gpCrowdSys = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", Update__9cCrowdSys);
#ifdef SKIP_ASM
void cCrowdSys::Update()
{
    for (int i = 0; i < mNumInstances; i++) {
        mpCrowdInstances[i].Update();
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", Init__9cCrowdSysPCcT1ii);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label

/**
 * Sets up the crowd system: @p n crowd instances, all sample lists cleared, then crowd.inf's GLOBAL and level sections.
 *
 * Allocates the instances (operator new[], "CrowdInstances") into mpCrowdInstances, clears every intensity's mAttack,
 * mDecay, mMaxBend and sample lists, gives each instance the cheer bank @p cheerBank (mCrowdBank), and reads the file
 * @p name with a FileParser: section "GLOBAL" and then section @p key go through cCrowdSys::ReadSection. cSSXAudio::InGameLoad
 * calls it with 2 instances in the multiplayer game path, else 1, and bank 5.
 *
 * @param name  the crowd.inf path
 * @param key  the section of the level
 * @param n  the number of crowd instances (viewports)
 * @param cheerBank  the bank the cheers play from
 */
void cCrowdSys::Init(const char* name, const char* key, int n, int cheerBank)
{
    mNumInstances = n;
    cCrowdInstance*& instances = mpCrowdInstances;
    instances = new ("CrowdInstances", 0, 0) cCrowdInstance[n];
    for (int i = 0; i < 3; i++) {
        mCrowdData[i].mAttack = 0.0f;
        mCrowdData[i].mDecay = 0.0f;
        mCrowdData[i].mMaxBend = 0.0f;
        mCrowdData[i].mAnticipate.FreeSamples();
        mCrowdData[i].mFall.FreeSamples();
        mCrowdData[i].mTrick.FreeSamples();
    }
    for (int i = 0; i < n; i++) {
        mpCrowdInstances[i].mCrowdBank = cheerBank;
    }
    FileParser infParser(name, 0x100);
    infParser.mPtr = infParser.mBasePtr;
    if (infParser.FindSection("GLOBAL")) ReadSection(&infParser);
    infParser.mPtr = infParser.mBasePtr;
    if (infParser.FindSection(key)) ReadSection(&infParser);
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", Shutdown__9cCrowdSys);
#ifdef SKIP_ASM
extern "C" void RemoveAllObjects__9cCrowdSys(cCrowdSys* self);

/**
 * Shuts the crowd system down: removes all crowd objects, destroys the crowd instances and frees the sample lists.
 *
 * Calls cCrowdSys::RemoveAllObjects, deletes the instance array (delete[]: each cCrowdInstance::~cCrowdInstance from
 * the last one down, then cMemMan_free) and clears mpCrowdInstances and mNumInstances, then clears every intensity's
 * mAttack, mDecay, mMaxBend and its ANTICIPATE, FALL and TRICK lists (tCrowdEventData::FreeSamples). cSSXAudio::InGamePurge and
 * _$_9cCrowdSys call it.
 */
void cCrowdSys::Shutdown()
{
    RemoveAllObjects();
    if (mpCrowdInstances != 0) {
        delete[] mpCrowdInstances;
        mpCrowdInstances = 0;
        mNumInstances = 0;
    }
    for (int i = 0; i < 3; i++) {
        mCrowdData[i].mAttack = 0.0f;
        mCrowdData[i].mDecay = 0.0f;
        mCrowdData[i].mMaxBend = 0.0f;
        mCrowdData[i].mAnticipate.FreeSamples();
        mCrowdData[i].mFall.FreeSamples();
        mCrowdData[i].mTrick.FreeSamples();
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", ReadSection__9cCrowdSysPv);
#ifdef SKIP_ASM
extern "C" int strcasecmp(const char* a, const char* b);

/**
 * Reads the crowd entries of one crowd.inf section until the end of the file.
 *
 * For each name, intensities 1..3 are tried: TRICK<n>, FALL<n> and ANTICIPATE<n> load a sample file into that list
 * (tCrowdEventData::LoadSample); ATTACK<n>, DECAY<n> and MAXBEND<n> set mAttack, mDecay and mMaxBend (FileParser::AssignFloat). Names
 * compare case-insensitively; others are skipped.
 *
 * @param parser  the FileParser positioned in the section
 */
void cCrowdSys::ReadSection(void* parser)
{
    cCrowdSys* crowdSys = this;
    char val[0x200];
    char key[0x200];
    while (!((FileParser*)parser)->IsEOF()) {
        const char* name = ((FileParser*)parser)->GetName();
        for (int i = 0; i < 3; i++) {
            sprintf(key, "TRICK%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignString(name, val);
                crowdSys->mCrowdData[i].mTrick.LoadSample(val, 0);
                break;
            }
            sprintf(key, "FALL%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignString(name, val);
                crowdSys->mCrowdData[i].mFall.LoadSample(val, 0);
                break;
            }
            sprintf(key, "ANTICIPATE%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignString(name, val);
                crowdSys->mCrowdData[i].mAnticipate.LoadSample(val, 0);
                break;
            }
            sprintf(key, "ATTACK%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignFloat(name, &crowdSys->mCrowdData[i].mAttack);
                break;
            }
            sprintf(key, "DECAY%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignFloat(name, &crowdSys->mCrowdData[i].mDecay);
                break;
            }
            sprintf(key, "MAXBEND%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignFloat(name, &crowdSys->mCrowdData[i].mMaxBend);
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", UnpackHandle__9cCrowdSysiPiT2);
#ifdef SKIP_ASM
/**
 * Splits a crowd object handle into its crowd instance (low 8 bits) and object slot (the rest).
 *
 * @param packedId  the handle from cCrowdSys::AddObject
 * @param outInstance  receives the crowd instance (viewport)
 * @param outSlot  receives the object slot
 */
void cCrowdSys::UnpackHandle(int packedId, int* outInstance, int* outSlot)
{
    *outInstance = packedId & 0xff;
    *outSlot = packedId >> 8;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", RemoveObject__9cCrowdSysif);
#ifdef SKIP_ASM
/**
 * Removes a crowd object by its handle (cCrowdInstance::RemoveObject), fading its ambient loop over @p fade.
 *
 * cWorldTriggerInstance::Stop calls it with 0.25 for a trigger with the crowd flag.
 *
 * @param id  the crowd object handle (cCrowdSys::AddObject), or negative for none
 * @param fade  the fade time
 */
void cCrowdSys::RemoveObject(int id, float fade)
{
    if (id >= 0 && mpCrowdInstances != 0) {
        int instance;
        int slot;
        UnpackHandle(id, &instance, &slot);
        mpCrowdInstances[instance].RemoveObject(slot, fade);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", SetObjectLoudness__9cCrowdSysii);
#ifdef SKIP_ASM
/**
 * Sets the loudness of a crowd object by its handle (cCrowdInstance::SetObjectLoudness).
 *
 * The world trigger update cWorldTriggerInstance::Update passes the trigger's level * 127.
 *
 * @param id  the crowd object handle (cCrowdSys::AddObject), or negative for none
 * @param value  the loudness, 0..127
 */
void cCrowdSys::SetObjectLoudness(int id, int value)
{
    if (id >= 0 && mpCrowdInstances != 0) {
        int instance;
        int slot;
        UnpackHandle(id, &instance, &slot);
        mpCrowdInstances[instance].SetObjectLoudness(slot, value);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", PlayTrickCheer__9cCrowdSysii);
#ifdef SKIP_ASM
/**
 * Plays a TRICK cheer at an intensity on the crowd instance of a viewport (cCrowdInstance::PlayTrickCheer), when instances exist.
 *
 * cSSXAudio::Land uses intensities 0..2 by the landed trick, and cSSXAudio::CheerOnStreamDoneCallback and cSSXAudio::OnFinishEvent use 0.
 *
 * @param slot  the crowd intensity (0..2)
 * @param i  the crowd instance (viewport)
 */
void cCrowdSys::PlayTrickCheer(int slot, int i)
{
    cCrowdInstance* crowdInstance = mpCrowdInstances;
    if (crowdInstance != 0) {
        crowdInstance[i].PlayTrickCheer(slot);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", PlayFallCheer__9cCrowdSysii);
#ifdef SKIP_ASM
/**
 * Plays a FALL cheer at an intensity on the crowd instance of a viewport (cCrowdInstance::PlayFallCheer), when instances exist.
 *
 * cSSXAudio::Wipeout (a wipeout) uses intensities 0..2.
 *
 * @param slot  the crowd intensity (0..2)
 * @param i  the crowd instance (viewport)
 */
void cCrowdSys::PlayFallCheer(int slot, int i)
{
    cCrowdInstance* crowdInstance = mpCrowdInstances;
    if (crowdInstance != 0) {
        crowdInstance[i].PlayFallCheer(slot);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", RequestAnticipation__9cCrowdSysi);
#ifdef SKIP_ASM
/**
 * Asks the crowd instance of a viewport for an anticipation cheer (cCrowdInstance::RequestAnticipation), when instances exist.
 *
 * cSSXAudio::LiftWithAirTime calls it as the rider leaves the ground.
 *
 * @param i  the crowd instance (viewport)
 */
void cCrowdSys::RequestAnticipation(int i)
{
    cCrowdInstance* crowdInstance = mpCrowdInstances;
    if (crowdInstance != 0) {
        crowdInstance[i].RequestAnticipation();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", CancelAnticipation__9cCrowdSysi);
#ifdef SKIP_ASM
/**
 * Cancels the anticipation cheer of a viewport's crowd instance (cCrowdInstance::CancelAnticipation), when instances exist.
 *
 * cSSXAudio::Land (nothing gained) and cSSXAudio::Wipeout call it.
 *
 * @param i  the crowd instance (viewport)
 */
void cCrowdSys::CancelAnticipation(int i)
{
    cCrowdInstance* crowdInstance = mpCrowdInstances;
    if (crowdInstance != 0) {
        crowdInstance[i].CancelAnticipation();
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", OpenObjectOpts__9cCrowdSys);
#ifdef SKIP_ASM
// The options that follow describe the crowd object that AddObject adds.
void cCrowdSys::OpenObjectOpts()
{
    OPTS_Open();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", AddObject__9cCrowdSysi);
#ifdef SKIP_ASM
// Returns a handle for the object (its slot, and its view in the low byte), or -1 when there is no crowd or no room.
int cCrowdSys::AddObject(int ambientPatch)
{
    if (mpCrowdInstances == 0) {
        return -1;
    }
    int handle = mpCrowdInstances[OPTS_GetViewport()].AddObject(this, ambientPatch);
    if (handle >= 0) {
        handle = (handle << 8) | OPTS_GetViewport();
    }
    OPTS_Close();
    return handle;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", RemoveAllObjects__9cCrowdSys);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Removes every crowd object of every crowd instance and destroys the bank monitor instances of the crowd callback.
 *
 * Calls cCrowdInstance::RemoveAllObjects(instance, 0) for each instance, then the bank monitor's vtable slot 3 with the
 * callback cCrowdSys::LoopPitchCallback. cSSXAudio::BANKMONITOR_DestroyAll and cCrowdSys::Shutdown call it.
 */
void cCrowdSys::RemoveAllObjects()
{
    for (int i = 0; i < mNumInstances; i++) {
        mpCrowdInstances[i].RemoveAllObjects(0.0f);
    }
    cBankManager* bankManager = this;
    bankManager->BANKMONITOR_DestroyAll(&cCrowdSys::LoopPitchCallback);
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", LoopPitchCallback__9cCrowdSysP20cBankMonitorInstancef);
#ifdef SKIP_ASM
/**
 * Monitor callback of the crowd voices: forwards to cCrowdInstance::UpdateLoopPitch for the crowd instance stored in the voice's mPtr.
 *
 * cCrowdInstance::Update and cCrowdInstance::AddObject install it on the loop voices.
 *
 * @param obj  the voice's monitor instance
 * @param dt  the elapsed time
 */
void cCrowdSys::LoopPitchCallback(cBankMonitorInstance* obj, float dt)
{
    ((cCrowdInstance*)((char*)obj->mPtr))->UpdateLoopPitch(obj, dt);
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", GetCurrentCheer__9cCrowdSysi);
#ifdef SKIP_ASM
/**
 * Returns the cheer value unk_18C of a crowd instance, or 0 for an index past mNumInstances.
 *
 * The value is intensity + 1 for a TRICK cheer, ~intensity for a FALL cheer, the anticipation intensity 1 or 2, or 0.
 * cCrowdMan2d::spawnMarkers (main/crowdman2d.cpp) reads it for instance 0.
 *
 * @param i  the crowd instance (viewport)
 * @return the cheer value
 */
int cCrowdSys::GetCurrentCheer(int i)
{
    if (i < mNumInstances) {
        return mpCrowdInstances[i].mCurrentCheer;
    }
    return 0;
}
#endif
