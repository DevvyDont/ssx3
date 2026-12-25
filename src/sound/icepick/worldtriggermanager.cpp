#include "common.h"
#include "bx/math3d.h"
#include "world/instancerecord.h"
#include "vtable.h"
#include "sound/ssxaudio.h"
#include "sound/streamsys.h"
#include "sound/bankmanager.h"
#include "main/game.h"
#include "sound/icepick/worldsound.h"
#include "sound/icepick/worldtriggermanager.h"
#include "ai/rider.h"
#include "object/instancenode.h"
#include "bx/bx.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "sound/audiointerface.h"


//99.88%
INCLUDE_ASM("sound/icepick/worldtriggermanager", WORLDTRIGGERMANAGER_Init__Fv);
#ifdef SKIP_ASM
/**
 * Creates the world trigger manager (gWorldTriggerManager, 0x344 bytes "WorldTriggerManager") if it does not
 * exist.
 */
void WORLDTRIGGERMANAGER_Init()
{
    if (gWorldTriggerManager == 0) {
        gWorldTriggerManager = new ("WorldTriggerManager", 0, 0) cWorldTriggerManager;
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", WORLDTRIGGERMANAGER_DeInit);
#ifdef SKIP_ASM

/**
 * Destroys the global world trigger manager, if there is one, and clears the pointer.
 *
 * Calls the destructor with flags 3, so the object's memory is freed too.
 */
extern "C" void WORLDTRIGGERMANAGER_DeInit()
{
    delete gWorldTriggerManager;
    gWorldTriggerManager = 0;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", __21cWorldTriggerInstance);
#ifdef SKIP_ASM
extern unsigned char str_empty_j[];

/**
 * Constructs a world trigger instance (0x70 bytes): clears every field, audio handle -1, last frame -1.0.
 *
 * Sets the handle (+0x30) to -1, the position's w (+0x2C) to 1.0, the swap string (+0x40) empty and the last animation
 * frame (+0x68) to -1.0; everything else is 0. The cWorldTriggerManager constructor runs it on each of its 40
 * instances.
 */
cWorldTriggerInstance::cWorldTriggerInstance()
{
    m_iAudioHandle = -1;
    m_vPosition.w = 1.0f;
    m_bInUse = 0;
    m_iObjectRef = 0;
    m_iVolNum = 0;
    m_eAudioTrigger = 0;
    m_fVolume = 0.0f;
    m_bPositional = 0;
    m_vPosition.x = 0.0f;
    m_vPosition.y = 0.0f;
    m_vPosition.z = 0.0f;
    m_bTouch = 0;
    m_bCrowdTrigger = 0;
    m_iSwapString[0] = str_empty_j[0];
    m_iLastAnimFrame = -1.0f;
    m_iBankReference = 0;
    m_iPatchReference = 0;
    m_bLastAnimFrameDecrease = 0;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", _$_21cWorldTriggerInstance);
#ifdef SKIP_ASM
/**
 * Destroys a world trigger instance: nothing to release; deletes the object when bit 0 of flags is set.
 *
 * cWorldTriggerManager::~cWorldTriggerManager calls it with 0 for each instance.
 */
cWorldTriggerInstance::~cWorldTriggerInstance()
{
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", SameTriggerInstance__21cWorldTriggerInstanceiii);
#ifdef SKIP_ASM
/**
 * Returns whether a world trigger instance is for the given object, audio volume and viewport.
 *
 * Compares objectRef with +0x4, volNum with +0x8 and viewPort with +0x3C.
 *
 * @param objectRef  the object reference
 * @param volNum  the audio volume number within the object
 * @param viewPort  the viewport
 * @return true on a match, else false
 */
bool cWorldTriggerInstance::SameTriggerInstance(int objectRef, int volNum, int viewPort)
{
    if (objectRef == m_iObjectRef
        && volNum == m_iVolNum
        && viewPort == m_iViewPort) {
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", Update__21cWorldTriggerInstance);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int CrowdTrigger__21cWorldTriggerInstancei(cWorldTriggerInstance* self, int idx);
extern "C" int cWorldTriggerInstance_TriggerToPatch(cWorldTriggerInstance* self, int idx, int* type, int* a, int* b, int c, int d);
extern "C" int SwapTriggerToString__21cWorldTriggerInstanceiPc(cWorldTriggerInstance* self, int idx, char* dst);
extern "C" void Reset__21cWorldTriggerInstance(cWorldTriggerInstance* self);
extern "C" int AfterCollisionTrigger__20cWorldTriggerManagerUi(cWorldTriggerManager* self, unsigned int i);
extern "C" int ObjectHit__20cWorldTriggerManageri(cWorldTriggerManager* self, int id);
extern "C" int SyncToAnimationTrigger__20cWorldTriggerManagerUi(cWorldTriggerManager* self, unsigned int i);
extern "C" int ObjectRefFirstFrame__20cWorldTriggerManageriP21cWorldTriggerInstance(cWorldTriggerManager* self, int objectRef,
    cWorldTriggerInstance* state);

// The options every sound of a trigger has: its volume, and its place when it has one.
static inline void SetTriggerOpts(cWorldTriggerInstance* trigger)
{
    cAudioInterface::bxAudio()->OPTS_Vol((int)(trigger->m_fVolume * 127.0f));
    cAudioInterface::bxAudio()->OPTS_VolControl(
        cAudioInterface::bxAudio()->GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0));
    if (trigger->m_bPositional != 0) {
        cAudioInterface::bxAudio()->OPTS_Position(&trigger->m_vPosition);
        cAudioInterface::bxAudio()->OPTS_ExternalVol(true);
        cAudioInterface::bxAudio()->OPTS_CloseOnEnd(false);
    }
    cAudioInterface::bxAudio()->OPTS_Viewport(trigger->m_iViewPort);
}

/**
 * Per-frame update of a touched world trigger instance: starts its sound once, then keeps its volume current.
 *
 * Without a sound (+0x30 == kAudioNotStarted): records whether it is a crowd trigger
 * (cWorldTriggerInstance::CrowdTrigger, +0x38); a non-crowd trigger whose object volume is already playing elsewhere
 * (cWorldTriggerManager::PlayingTriggerInstance) is reset (cWorldTriggerInstance::Reset). It resolves the bank and
 * patch (cWorldTriggerInstance_TriggerToPatch, kept in +0x60 / +0x64); a no-audio trigger gets the handle kAudioNone. A
 * swap trigger (kSwapTriggerBank) needs the focus rider's viewport, no other swap trigger playing
 * (cWorldTriggerManager::SwapTriggerPlaying) and its swap string (cWorldTriggerInstance::SwapTriggerToString); its
 * string goes to func_0029B818 and it plays only when that returns 1.
 *
 * The sound plays only when the trigger is not an after-collision trigger (cWorldTriggerManager::AfterCollisionTrigger) or its object was hit
 * (cWorldTriggerManager::ObjectHit); a sync-to-animation trigger (cWorldTriggerManager::SyncToAnimationTrigger) also waits for its object's first frame (cWorldTriggerManager::ObjectRefFirstFrame).
 * Crowd triggers go to the crowd system (cCrowdSys::OpenObjectOpts, cCrowdSys::AddObject); others play through cBankSys::SFX_Begin-style
 * options with volume +0x10 x 127, volume control 5, the position (+0x20) when positional and the viewport, ending in
 * cBankSys::SFX_End.
 *
 * With a sound: a sync-to-animation trigger restarts on each new first frame (stopping the old handle with a 0.1 s
 * fade); otherwise the volume is re-applied (cCrowdSys::SetObjectLoudness for crowd triggers, else the bank monitor instance's volume
 * through cBankMonitor_BANKMONITOR_GetHandle). Called by cWorldTriggerManager::Update for touched instances.
 *
 */
void cWorldTriggerInstance::Update()
{
    int rec[3];
    int swapResult;
    if (m_iAudioHandle == cWorldTriggerInstance::kAudioNotStarted) {
        if (CrowdTrigger(m_eAudioTrigger) != 0)
            m_bCrowdTrigger = 1;
        else
            m_bCrowdTrigger = 0;
        if (m_bCrowdTrigger == 0) {
            if (gWorldTriggerManager->PlayingTriggerInstance(m_iObjectRef, m_iVolNum, this) != 0) {
                Reset();
                return;
            }
        }
        {
            int ok = TriggerToPatch(m_eAudioTrigger, rec[0], rec[1], &rec[2], m_iViewPort,
                                    eTriggerToPatchCheck_General);
            m_iBankReference = rec[0];
            m_iPatchReference = rec[1];
            if (!ok) {
                Reset();
                return;
            }
        }
        if (rec[2] != 0) {
            m_iAudioHandle = cWorldTriggerInstance::kAudioNone;
            return;
        }
        swapResult = -1;
        if (rec[0] == kSwapTriggerBank) {
            if (cAudioInterface::bxAudio()->GetFocusRider(-1)->mViewIndex != m_iViewPort) {
                Reset();
                return;
            }
            swapResult = gWorldTriggerManager->SwapTriggerPlaying(m_eAudioTrigger);
            if (swapResult > 0) {
                Reset();
                return;
            }
            if (strcmp(m_iSwapString, "") == 0) {
                if (SwapTriggerToString(m_eAudioTrigger, m_iSwapString) == 0) {
                    Reset();
                    return;
                }
            }
            swapResult = cAudioInterface::bxAudio()->SwapBankStart(m_iSwapString, rec[0]);
        }
        if (gWorldTriggerManager->AfterCollisionTrigger(m_eAudioTrigger) == 0
            || gWorldTriggerManager->ObjectHit(m_iObjectRef) != 0) {
            if (rec[0] == kSwapTriggerBank && swapResult != 1)
                return;
            if (gWorldTriggerManager->SyncToAnimationTrigger(m_eAudioTrigger) != 0) {
                if (gWorldTriggerManager->ObjectRefFirstFrame(m_iObjectRef, this) == 0) {
                    m_iAudioHandle = cWorldTriggerInstance::kAudioNone;
                    return;
                }
            }
            if (m_bCrowdTrigger != 0) {
                cAudioInterface::bxAudio()->OpenObjectOpts();
                SetTriggerOpts(this);
                m_iAudioHandle = cAudioInterface::bxAudio()->AddObject(rec[1]);
                return;
            }
            cAudioInterface::bxAudio()->SFX_Begin(rec[0], rec[1]);
            SetTriggerOpts(this);
            m_iAudioHandle = cAudioInterface::bxAudio()->SFX_End();
            return;
        }
        Reset();
        return;
    }
    if (gWorldTriggerManager->SyncToAnimationTrigger(m_eAudioTrigger) != 0
        && gWorldTriggerManager->ObjectRefFirstFrame(m_iObjectRef, this) != 0) {
        if (m_iAudioHandle != cWorldTriggerInstance::kAudioNone)
            cAudioInterface::bxAudio()->BANKMONITOR_StopHandle(
                    m_iAudioHandle, 1, 0.1f);
        cAudioInterface::bxAudio()->SFX_Begin(m_iBankReference, m_iPatchReference);
        SetTriggerOpts(this);
        m_iAudioHandle = cAudioInterface::bxAudio()->SFX_End();
        return;
    }
    if (m_bCrowdTrigger != 0) {
        if (m_iAudioHandle == cWorldTriggerInstance::kAudioNone)
            return;
        cAudioInterface::bxAudio()->SetObjectLoudness(m_iAudioHandle, (int)(m_fVolume * 127.0f));
        return;
    }
    if (m_iAudioHandle == cWorldTriggerInstance::kAudioNone)
        return;
    {
        cBankMonitorInstance* bankInstance = cAudioInterface::bxAudio()->BANKMONITOR_GetHandle(m_iAudioHandle, 1);
        if (bankInstance == 0)
            return;
        bankInstance->mBaseVol = (int)(m_fVolume * 127.0f);
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", Stop__21cWorldTriggerInstance);
#ifdef SKIP_ASM
/**
 * Stops a world audio trigger instance's sound and resets the instance.
 *
 * If the handle at +0x30 (On Tour m_iAudioHandle) is live (not kAudioNone) it is stopped with a 0.25 s fade: through
 * the crowd system (cCrowdSys::RemoveObject on gSSXAudio, cAudioInterface::bxAudio) when the crowd flag at +0x38 is set, else
 * through cBankMonitor_BANKMONITOR_StopHandle on the bank monitor. Then the handle becomes kAudioNotStarted, the swap
 * name at +0x40 is emptied (On Tour strcpy(name, "")), +0x68 (On Tour m_iLastAnimFrame) is set to -1.0f and +0x60,
 * +0x64 and +0x6C are zeroed.
 *
 */
void cWorldTriggerInstance::Stop()
{
    if (m_bCrowdTrigger != 0) {
        if (m_iAudioHandle != kAudioNone) {
            cAudioInterface::bxAudio()->RemoveObject(m_iAudioHandle, 0.25f);
        }
    } else if (m_iAudioHandle != kAudioNone) {
        cAudioInterface::bxAudio()->BANKMONITOR_StopHandle(
                m_iAudioHandle, 1, 0.25f);
    }
    m_iAudioHandle = kAudioNotStarted;
    m_iSwapString[0] = str_empty_j[0];
    m_iLastAnimFrame = -1.0f;
    m_iBankReference = 0;
    m_iPatchReference = 0;
    m_bLastAnimFrameDecrease = 0;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", cWorldTriggerInstance_TriggerToPatch);
#ifdef SKIP_ASM
extern "C" int cWorldTriggerManager_TriggerToPatch(cWorldTriggerManager* self, int idx, int* type, int* a, int* b, int c, int d);

/**
 * Looks up a world trigger's bank and patch through the manager (cWorldTriggerManager_TriggerToPatch).
 *
 * The instance itself is not used; gWorldTriggerManager answers.
 *
 * @param trigger  the trigger number
 * @param bank  out: the sound bank
 * @param patch  out: the patch
 * @param noAudio  out: 1 when the trigger plays no bank sound
 * @param viewPort  the viewport
 * @param check  the lookup kind (0 general, 1 crowd, 2 swap)
 * @return cWorldTriggerManager_TriggerToPatch's result
 */
int cWorldTriggerInstance::TriggerToPatch(int trigger, int& bank, int& patch, int* noAudio, int viewPort,
                                          eTriggerToPatchCheck check)
{
    return gWorldTriggerManager->TriggerToPatch(trigger, bank, patch, noAudio, viewPort, check);
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", CrowdTrigger__21cWorldTriggerInstancei);
#ifdef SKIP_ASM
/**
 * Returns whether a world trigger plays from the crowd bank (kCrowdTriggerBank from an eTriggerToPatchCheck_Crowd
 * TriggerToPatch lookup).
 *
 * Likely bug: for a trigger type TriggerToPatch does not resolve with a nonzero check, bank is left uninitialised and
 * compared anyway.
 *
 * @param trigger  the trigger number
 * @return true for a crowd trigger, else false
 */
bool cWorldTriggerInstance::CrowdTrigger(int trigger)
{
    int bank;
    int patch;
    int noAudio;
    gWorldTriggerManager->TriggerToPatch(trigger, bank, patch, &noAudio, 0, eTriggerToPatchCheck_Crowd);
    return bank == kCrowdTriggerBank;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", SwapTriggerToString__21cWorldTriggerInstanceiPc);
#ifdef SKIP_ASM
extern "C" int SwapTriggerToString__20cWorldTriggerManageriPc(cWorldTriggerManager* self, int idx, char* dst);

/**
 * Copies a swap trigger's string into dst through the manager (cWorldTriggerManager::SwapTriggerToString on gWorldTriggerManager).
 *
 * @param idx  the trigger number
 * @param dst  receives the string
 * @return cWorldTriggerManager::SwapTriggerToString's result (1 when copied)
 */
int cWorldTriggerInstance::SwapTriggerToString(int idx, char* dst)
{
    return gWorldTriggerManager->SwapTriggerToString(idx, dst);
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", Reset__21cWorldTriggerInstance);
#ifdef SKIP_ASM
/**
 * Resets a world trigger instance to unused: no sound (-1), untouched, empty swap string, last frame -1.0.
 *
 * Clears +0x0, +0x34, the bank and patch references (+0x60, +0x64) and +0x6C.
 */
void cWorldTriggerInstance::Reset()
{
    m_bInUse = 0;
    m_iAudioHandle = -1;
    m_bTouch = 0;
    m_iSwapString[0] = str_empty_j[0];
    m_iLastAnimFrame = -1.0f;
    m_iBankReference = 0;
    m_iPatchReference = 0;
    m_bLastAnimFrameDecrease = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/icepick/worldtriggermanager", __20cWorldTriggerManager);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

/**
 * Constructs the world trigger manager: resets its state, builds 40 trigger instances and loads the trigger
 * info.
 *
 * The instances are a new[] array ("m_aWorldTriggerInstances", 0x70 bytes each, behind the array cookie).
 */
cWorldTriggerManager::cWorldTriggerManager()
{
    mNumHitObjects = 0;
    mLastHitObjectResult = 0;
    mLastHitObject = -1;
    mLastHitObjectChecked = -1;
    mMonitorTriggers = 1;
    m_aWorldTriggerInstances = new ("m_aWorldTriggerInstances", 0, 0) cWorldTriggerInstance[40];
    m_pcTriggerInfoFile = 0;
    LoadTriggerInfo();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/icepick/worldtriggermanager", _$_20cWorldTriggerManager);
#ifdef SKIP_ASM
/**
 * Destroys the world trigger manager: destroys its trigger instances, frees the array, then frees the object
 * if asked.
 */
cWorldTriggerManager::~cWorldTriggerManager()
{
    delete[] m_aWorldTriggerInstances;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", LoadTriggerInfo__20cWorldTriggerManager);
#ifdef SKIP_ASM
extern "C" char* FILE_loadpack(const char* name, int a1);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
extern char* str_p5H;

// PORT: the unit declares LoadTriggerInfo as void (the ctor ignores it); the body returns 0/1. Bound by asm label.

/**
 * Loads the sound trigger definitions from data/config/watrig.adl and indexes them by entry.
 *
 * Each entry's type decides its size (eTRIGGERTYPE_Banked, _Random, _Swap and _Advanced are 6, 14, 12 and 4 words); the
 * index ("m_aTriggerInfoInstances") holds type and data pointer for entries 2 onwards. A missing file leaves the
 * manager with no trigger info.
 *
 * @return false when the file's first byte is nonzero (rejected), otherwise true
 */
bool cWorldTriggerManager::LoadTriggerInfo()
{
    if (BXFILE_exists(str_p5H) != 0) {
        char* data = FILE_loadpack(str_p5H, 0);
        tTriggerInfoFileHeader* file = (tTriggerInfoFileHeader*)data;
        m_pcTriggerInfoFile = data;
        if (file->mFormatFlag != 0) {
            return false;
        }
        m_iNumTriggers = file->mNumTriggers + 2;
        m_aTriggerInfo = (tTriggerTypePointer*)operator_new(m_iNumTriggers * 8, "m_aTriggerInfoInstances", 0, 0);
        int* cursor = file->mRecords;
        for (int i = 2; i < m_iNumTriggers; i++) {
            m_aTriggerInfo[i].m_TriggerType = *cursor;
            m_aTriggerInfo[i].m_pTriggerTypeStruct = (tTriggerType*)cursor;
            int trigType = *cursor;
            if (trigType == eTRIGGERTYPE_Banked) {
                cursor += 6;
            } else if (trigType == eTRIGGERTYPE_Random) {
                cursor += 14;
            } else if (trigType == eTRIGGERTYPE_Swap) {
                cursor += 12;
            } else if (trigType == eTRIGGERTYPE_Advanced) {
                cursor += 4;
            }
        }
    } else {
        m_pcTriggerInfoFile = 0;
        m_iNumTriggers = 0;
        m_aTriggerInfo = 0;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", UnloadTriggerInfo__20cWorldTriggerManager);
#ifdef SKIP_ASM
/**
 * Frees the loaded trigger info: MEM_free on the file (+0x338), cMemMan_free on the table (+0x33C), count 0.
 *
 * Does nothing when no file is loaded.
 *
 */
void cWorldTriggerManager::UnloadTriggerInfo()
{
    char* file = m_pcTriggerInfoFile;
    if (file != 0) {
        MEM_free(file);
        tTriggerTypePointer* table = m_aTriggerInfo;
        m_pcTriggerInfoFile = 0;
        if (table != 0) {
            cMemMan_free(table);
        }
        m_iNumTriggers = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", GetFreeInstance__20cWorldTriggerManager);
#ifdef SKIP_ASM
/**
 * Returns the first unused world trigger instance of the 40, or 0 when all are in use.
 *
 * @return the free instance, or 0
 */
cWorldTriggerInstance* cWorldTriggerManager::GetFreeInstance()
{
    for (int i = 0; i < 40; i++) {
        if (m_aWorldTriggerInstances[i].m_bInUse == 0) {
            return &m_aWorldTriggerInstances[i];
        }
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/icepick/worldtriggermanager", GetTriggerInstance__20cWorldTriggerManageriii);
#ifdef SKIP_ASM
/**
 * Returns the in-use world trigger instance for an object, volume and viewport (cWorldTriggerInstance::SameTriggerInstance), or 0.
 *
 * @param objectRef  the object reference
 * @param volNum  the audio volume number
 * @param viewPort  the viewport
 * @return the instance, or 0
 */
cWorldTriggerInstance* cWorldTriggerManager::GetTriggerInstance(int objectRef, int volNum, int viewPort)
{
    for (int i = 0; i < 40; i++) {
        if (m_aWorldTriggerInstances[i].m_bInUse != 0
            && m_aWorldTriggerInstances[i].SameTriggerInstance(objectRef, volNum, viewPort)) {
            return &m_aWorldTriggerInstances[i];
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", cWorldTriggerManager_HandleTrigger);
#ifdef SKIP_ASM
/**
 * Records a world audio trigger hit for this frame: finds or claims its instance, fills it and touches it.
 *
 * Only while triggers are monitored (+0x334, set by cWorldTriggerManager::MonitorTriggers). An existing instance (cWorldTriggerManager::GetTriggerInstance) gets the new
 * volume; otherwise a free one (cWorldTriggerManager::GetFreeInstance) is marked in use with the object, volume number, viewport, trigger,
 * volume, positional flag and position (w 1.0). Note: the free instance is not checked for 0. Either way +0x34
 * (touched) is set so cWorldTriggerManager::Update keeps it playing. Called by cWorldSound::TriggerGridAudioNode.
 *
 * @param objectRef  the object reference
 * @param volNum  the audio volume number in the object
 * @param viewPort  the viewport
 * @param audioTrigger  the trigger number
 * @param positional  nonzero to play at pos
 * @param volume  the volume (0..1)
 * @param pos  the sound position
 */
void cWorldTriggerManager::HandleTrigger(int objectRef, int volNum, int viewPort, int audioTrigger, int positional,
                                         float volume, const t3Vector& pos)
{
    t3Vector localPos = pos;
    if (mMonitorTriggers != 0) {
        cWorldTriggerInstance* triggerInst = (cWorldTriggerInstance*)GetTriggerInstance(objectRef, volNum, viewPort);
        if (((char*)triggerInst) == 0) {
            t4Vector pos4;
            pos4 = t4Vector(localPos.x, localPos.y, localPos.z, 1.0f);
            triggerInst = (cWorldTriggerInstance*)GetFreeInstance();
            triggerInst->m_bInUse = 1;
            triggerInst->m_iObjectRef = objectRef;
            triggerInst->m_iVolNum = volNum;
            triggerInst->m_iViewPort = viewPort;
            triggerInst->m_eAudioTrigger = audioTrigger;
            triggerInst->m_fVolume = volume;
            triggerInst->m_bPositional = positional;
            triggerInst->m_vPosition = pos4;
        } else {
            triggerInst->m_fVolume = volume;
        }
        triggerInst->m_bTouch = 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/icepick/worldtriggermanager", Update__20cWorldTriggerManager);
#ifdef SKIP_ASM
// PORT: cSSXAudio::SwapBankStopped is an empty stub whose caller passes (mgr, name).
void cSSXAudio_SwapBankStopped_2(void* mgr, void* name) __asm__("SwapBankStopped__9cSSXAudio");

// Tells the audio system the instance's swap bank stopped (cSSXAudio::SwapBankStopped with its swap string). An inline
// function's argument keeps retail's index-first address add for &m_aWorldTriggerInstances[i].
static inline void swapBankStopped(cSSXAudio* audio, cWorldTriggerInstance* inst)
{
    cSSXAudio_SwapBankStopped_2(audio, inst->m_iSwapString);
}

/**
 * Per-frame update of the world triggers: stops untouched instances, updates touched ones, clears the touches.
 *
 * Skipped while the sound effects are paused (mSFXPaused). For each in-use instance: when untouched it releases a swap
 * string (cSSXAudio::SwapBankStopped), marks it unused and stops it (cWorldTriggerInstance::Stop); when touched it runs
 * cWorldTriggerInstance::Update. Called every frame from the game (cGame::renderVideo).
 */
void cWorldTriggerManager::Update()
{
    if (cAudioInterface::bxAudio()->mSFXPaused != 0) return;
    for (int i = 0; i < 40; i++) {
        if (m_aWorldTriggerInstances[i].m_bInUse == true) {
            if (m_aWorldTriggerInstances[i].m_bTouch == 0) {
                if (strcmp((&m_aWorldTriggerInstances[i])->m_iSwapString, "")) {
                    swapBankStopped(cAudioInterface::bxAudio(), &m_aWorldTriggerInstances[i]);
                }
                m_aWorldTriggerInstances[i].m_bInUse = 0;
                m_aWorldTriggerInstances[i].Stop();
            } else {
                m_aWorldTriggerInstances[i].Update();
            }
            m_aWorldTriggerInstances[i].m_bTouch = 0;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/icepick/worldtriggermanager", StopAllTriggers__20cWorldTriggerManager);
#ifdef SKIP_ASM
/**
 * Stops every active world audio trigger instance.
 *
 * Walks the 40 instances in the array at this+0; each whose active flag (m_bInUse) is set is marked inactive and
 * stopped with cWorldTriggerInstance::Stop.
 */
void cWorldTriggerManager::StopAllTriggers()
{
    for (int i = 0; i < 40; i++) {
        if (m_aWorldTriggerInstances[i].m_bInUse == true) {
            m_aWorldTriggerInstances[i].m_bInUse = 0;
            m_aWorldTriggerInstances[i].Stop();
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", StopTrigger__20cWorldTriggerManageri);
#ifdef SKIP_ASM
/**
 * Stops every in-use world trigger instance playing trigger id (marks it unused, cWorldTriggerInstance::Stop).
 *
 * @param id  the trigger number
 */
void cWorldTriggerManager::StopTrigger(int id)
{
    for (int i = 0; i < 40; i++) {
        if (m_aWorldTriggerInstances[i].m_bInUse == true
            && (&m_aWorldTriggerInstances[i])->m_eAudioTrigger == id) {
            m_aWorldTriggerInstances[i].m_bInUse = 0;
            m_aWorldTriggerInstances[i].Stop();
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", cWorldTriggerManager_HandleCollision);
#ifdef SKIP_ASM
extern "C" int HasAfterCollisionTrigger__20cWorldTriggerManageri(cWorldTriggerManager* self, int inst);
extern "C" void AddHitObject__20cWorldTriggerManageri(cWorldTriggerManager* self, int id);


/**
 * Plays the sound of a world trigger hit by a rider (collision): returns its handle, or -1.
 *
 * A trigger whose info type is eTRIGGERTYPE_Swap returns -1. When inst differs from the last hit object (+0x328) and
 * has an after-collision trigger (cWorldTriggerManager::HasAfterCollisionTrigger) it is added to the hit objects
 * (cWorldTriggerManager::AddHitObject); inst becomes the last hit object. Resolves the bank and patch
 * (cWorldTriggerManager_TriggerToPatch, viewport 1); with audio it plays them like cBankSys::SFX_Begin / SFX_End with
 * volume vol, volume control 7 and, for a rider, the rider's position (+0x110) and cSSXAudio_GetClosestCamera1. Called
 * by cSSXAudio_CollisionSound.
 *
 * @param inst  the hit object (its instance record, kept as an int as On Tour's Inst), or 0
 * @param id  the trigger number
 * @param rider  the rider, or 0
 * @param vol  the volume (0..127)
 * @return the sound handle, or -1
 */
int cWorldTriggerManager::HandleCollision(int inst, int id, cRider* rider, int vol)
{
    if (m_aTriggerInfo[id].m_TriggerType == eTRIGGERTYPE_Swap)
        return -1;
    if (inst != 0)
    {
        if (inst != mLastHitObject)
        {
            if (HasAfterCollisionTrigger(inst))
                AddHitObject(inst);
        }
        mLastHitObject = inst;
    }
    int type, patch, noAudio;
    if (TriggerToPatch(id, type, patch, &noAudio, 1, eTriggerToPatchCheck_General) != 0 && noAudio == 0)
    {
        cAudioInterface::bxAudio()->SFX_Begin(type, patch);
        cAudioInterface::bxAudio()->OPTS_Vol(vol);
        cAudioInterface::bxAudio()->OPTS_VolControl(
            cAudioInterface::bxAudio()->GetCurrAppliedVolumePtr(keVolumeControl_Collision, 0));
        if (rider != 0) {
            cAudioInterface::bxAudio()->OPTS_Position(&rider->mPosition);
            cAudioInterface::bxAudio()->OPTS_Viewport(cAudioInterface::bxAudio()->GetClosestCamera(rider));
            cAudioInterface::bxAudio()->OPTS_StaticPos();
        }
        return cAudioInterface::bxAudio()->SFX_End();
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", cWorldTriggerManager_TriggerToPatch);
#ifdef SKIP_ASM
extern "C" int cWorldTriggerManager_AdvancedTriggerToPatch(cWorldTriggerManager* self, int type, int* a, int* b, int* c, int arg);

/**
 * Looks up the sound bank and patch a world audio trigger plays.
 *
 * Clears *noAudio. A trigger number at or past m_iNumTriggers gives bank 0, patch 0 and returns 0. Otherwise the
 * m_aTriggerInfo entry decides: eTRIGGERTYPE_Banked gives its tBankedTrigger's bank and patch; eTRIGGERTYPE_Random
 * gives its tRandomTrigger's bank and one of the four patches, picked with BXrand (cSoundSys::SndRand) by the weights
 * out of m_iTotalWeight; type 3 (Swap) gives bank 3 and patch 0. Other types go to
 * cWorldTriggerManager_AdvancedTriggerToPatch when @p check is 0; with another @p check they return 1 and leave *bank
 * and *patch unwritten.
 *
 * @param trigger   the trigger number
 * @param bank      out: the sound bank
 * @param patch     out: the patch in the bank
 * @param noAudio   out: 1 when the trigger plays no bank sound (set only by the advanced path)
 * @param viewPort  the viewport the trigger fired in
 * @param check     which lookup is wanted (On Tour eTriggerToPatchCheck: 0 general, 1 crowd, 2 swap)
 * @return 1 when the trigger was resolved, 0 for a trigger number out of range (or the advanced path's result)
 */
int cWorldTriggerManager::TriggerToPatch(int trigger, int& bank, int& patch, int* noAudio, int viewPort,
                                         eTriggerToPatchCheck check)
{
    *noAudio = 0;
    if (trigger >= m_iNumTriggers) {
        bank = 0;
        patch = 0;
        return 0;
    }
    int result = 1;
    int triggerType = m_aTriggerInfo[trigger].m_TriggerType;
    if (triggerType == eTRIGGERTYPE_Swap) {
        bank = triggerType;
        patch = 0;
    } else if (triggerType == eTRIGGERTYPE_Banked) {
        bank = ((tBankedTrigger*)m_aTriggerInfo[trigger].m_pTriggerTypeStruct)->m_iBank;
        patch = ((tBankedTrigger*)m_aTriggerInfo[trigger].m_pTriggerTypeStruct)->m_iPatch;
    } else if (triggerType == eTRIGGERTYPE_Random) {
        bank = ((tRandomTrigger*)m_aTriggerInfo[trigger].m_pTriggerTypeStruct)->m_iBank;
        cSSXAudio* audio = cAudioInterface::bxAudio();
        cSoundSys& soundSys = *audio;
        int rnd = soundSys.SndRand();
        tRandomTrigger* randomData = (tRandomTrigger*)m_aTriggerInfo[trigger].m_pTriggerTypeStruct;
        int pick = (unsigned)((rnd & 0x7FFF) * randomData->m_iTotalWeight) / 0x7FFF;
        if (pick < randomData->m_aiWeight[0]) patch = randomData->m_aiPatch[0];
        else if (pick < randomData->m_aiWeight[1] + randomData->m_aiWeight[0]) patch = randomData->m_aiPatch[1];
        else if (pick < randomData->m_aiWeight[2] + randomData->m_aiWeight[1] + randomData->m_aiWeight[0])
            patch = randomData->m_aiPatch[2];
        else patch = randomData->m_aiPatch[3];
    } else if (check == eTriggerToPatchCheck_General) {
        result = AdvancedTriggerToPatch(trigger, bank, patch, noAudio, viewPort);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", cWorldTriggerManager_AdvancedTriggerToPatch);
#ifdef SKIP_ASM
/**
 * Resolves an advanced world audio trigger: only kAUDIO_TRIGGER_PA_Trigger (77) is known, and it plays through the
 * audio system itself.
 *
 * Clears *bank, *patch and *noAudio. For kAUDIO_TRIGGER_PA_Trigger it sets *noAudio to 1 and returns
 * cSSXAudio::SpeakPAPlace(gSSXAudio, no rider, 1, @p viewPort); any other trigger returns 0.
 *
 * @param trigger   the trigger number
 * @param bank      out: the sound bank (always 0)
 * @param patch     out: the patch in the bank (always 0)
 * @param noAudio   out: 1 when the trigger plays no bank sound of its own (On Tour noaudio)
 * @param viewPort  the viewport the trigger fired in
 * @return 0, or cSSXAudio::SpeakPAPlace's result for kAUDIO_TRIGGER_PA_Trigger
 */
int cWorldTriggerManager::AdvancedTriggerToPatch(int trigger, int& bank, int& patch, int* noAudio, int viewPort)
{
    int found = 0;
    bank = 0;
    patch = 0;
    *noAudio = 0;
    if (trigger == kAUDIO_TRIGGER_PA_Trigger) {
        *noAudio = 1;
        found = cAudioInterface::bxAudio()->SpeakPAPlace(0, 1, viewPort);
    }
    return found;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", SwapTriggerToString__20cWorldTriggerManageriPc);
#ifdef SKIP_ASM
// NOTE: cWorldTriggerManager::AdvancedTriggerToString is a `return 0` stub; this caller leaves idx/out live in a1/a2 at the call,
// so the original most likely passed them through (the stub ignores them).
int cWorldTriggerManager_AdvancedTriggerToString_3(void* self, int idx, char* out) __asm__("AdvancedTriggerToString__20cWorldTriggerManager");

struct sWorldTriggerInfo8 {
    int type;
    char* data;
};

/**
 * Copies a swap trigger's string: an eTRIGGERTYPE_Swap trigger's text (+0x10 of its data); eTRIGGERTYPE_Advanced goes
 * to cWorldTriggerManager::AdvancedTriggerToString.
 *
 * Returns 0 for a trigger number at or past the count (+0x340) and for other types.
 *
 * @param idx  the trigger number
 * @param out  receives the string
 * @return 1 when copied, else 0 (or cWorldTriggerManager::AdvancedTriggerToString's 0)
 */
int cWorldTriggerManager::SwapTriggerToString(int idx, char* out)
{
    if (idx < m_iNumTriggers) {
        sWorldTriggerInfo8* list = (sWorldTriggerInfo8*)m_aTriggerInfo;
        if (list[idx].type == eTRIGGERTYPE_Swap) {
            strcpy(out, list[idx].data + 0x10);
            return 1;
        }
        if (list[idx].type == eTRIGGERTYPE_Advanced) {
            return cWorldTriggerManager_AdvancedTriggerToString_3(this, idx, out);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", AdvancedTriggerToString__20cWorldTriggerManager);
#ifdef SKIP_ASM
/**
 * Returns 0: the advanced-trigger string lookup is a stub.
 *
 * cWorldTriggerManager::SwapTriggerToString reaches it for type-4 triggers with the trigger and buffer still in the argument registers.
 *
 * @return 0
 */
int cWorldTriggerManager::AdvancedTriggerToString()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", SwapTriggerPlaying__20cWorldTriggerManageri);
#ifdef SKIP_ASM
/**
 * Counts the in-use instances that hold a swap string and play a trigger other than id.
 *
 * cWorldTriggerInstance::Update does not start a swap trigger while this is above 0.
 *
 * @param id  the trigger to leave out
 * @return the count
 */
int cWorldTriggerManager::SwapTriggerPlaying(int id)
{
    int n = 0;
    for (int i = 0; i < 40; i++) {
        if (m_aWorldTriggerInstances[i].m_bInUse == true
            && strcmp((&m_aWorldTriggerInstances[i])->m_iSwapString, "")) {
            if ((&m_aWorldTriggerInstances[i])->m_eAudioTrigger != id) n++;
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", PlayingTriggerInstance__20cWorldTriggerManageriiP21cWorldTriggerInstance);
#ifdef SKIP_ASM
/**
 * Returns whether another in-use instance (not except) plays the same object and audio volume.
 *
 * @param objectRef  the object reference
 * @param volNum  the audio volume number
 * @param except  the instance to ignore
 * @return true when one exists, else false
 */
bool cWorldTriggerManager::PlayingTriggerInstance(int objectRef, int volNum, cWorldTriggerInstance* except)
{
    for (int i = 0; i < 40; i++) {
        cWorldTriggerInstance* triggerInst = &m_aWorldTriggerInstances[i];
        if (triggerInst->m_bInUse == true && triggerInst != except
            && triggerInst->m_iObjectRef == objectRef
            && triggerInst->m_iVolNum == volNum) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", HasAfterCollisionTrigger__20cWorldTriggerManageri);
#ifdef SKIP_ASM
/**
 * Returns whether any of an object's four audio volumes uses an after-collision trigger (cWorldTriggerManager::AfterCollisionTrigger).
 *
 * The trigger numbers come from the game's cWorldSound (cWorldSound::GetAudioVolumeTriggers). Called by cWorldTriggerManager_HandleCollision.
 *
 * @param inst  the instance record, as an int (On Tour pInst)
 * @return true when one of them is
 */
bool cWorldTriggerManager::HasAfterCollisionTrigger(int inst)
{
    // ORIGINAL-PTR: On Tour's HasAfterCollisionTrigger(int pInst) passes the int object handle on to
    // cWorldSound::GetAudioVolumeTriggers(tInstanceRecord* pInst, ...).
    int ids[4];
    cAudioInterface::getGame()->WorldSound->GetAudioVolumeTriggers((tInstanceRecord*)inst,
        ids[0], ids[1], ids[2], ids[3]);
    if (AfterCollisionTrigger(ids[0])) {
        return true;
    }
    if (AfterCollisionTrigger(ids[1])) {
        return true;
    }
    if (AfterCollisionTrigger(ids[2])) {
        return true;
    }
    return AfterCollisionTrigger(ids[3]) != 0;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", AfterCollisionTrigger__20cWorldTriggerManagerUi);
#ifdef SKIP_ASM
/**
 * Returns whether trigger i is an after-collision trigger: its m_HitObjectTrigger is set (never for i < 2).
 *
 * @param i  the trigger number
 * @return true for an after-collision trigger
 */
bool cWorldTriggerManager::AfterCollisionTrigger(unsigned int i)
{
    if (i < 2) {
        return false;
    }
    tTriggerTypePointer* refs = m_aTriggerInfo;
    return refs[i].m_pTriggerTypeStruct->m_HitObjectTrigger == true;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", ObjectHit__20cWorldTriggerManageri);
#ifdef SKIP_ASM
/**
 * Returns whether an object is in the hit-object list (+0x4, count +0x324), caching the last answer.
 *
 * The last asked object and result are kept in +0x32C / +0x330.
 *
 * @param id  the object
 * @return 1 when it was hit, else 0
 */
int cWorldTriggerManager::ObjectHit(int id)
{
    if (id == mLastHitObjectChecked) {
        return mLastHitObjectResult;
    }
    int i = mNumHitObjects - 1;
    mLastHitObjectChecked = id;
    for (; i >= 0; i--) {
        if (mHitObjects[i] == id) {
            mLastHitObjectResult = 1;
            return 1;
        }
    }
    mLastHitObjectResult = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", AddHitObject__20cWorldTriggerManageri);
#ifdef SKIP_ASM
/**
 * Adds an object to the hit-object list (at most 200) when not already there and invalidates the cache.
 *
 * @param id  the object
 */
void cWorldTriggerManager::AddHitObject(int id)
{
    if (ObjectHit(id) == 0) {
        if (mNumHitObjects < 200) {
            mHitObjects[mNumHitObjects] = id;
            mNumHitObjects++;
        }
        mLastHitObjectChecked = -1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/icepick/worldtriggermanager", Reset__20cWorldTriggerManager);
#ifdef SKIP_ASM
/**
 * Stops all world audio triggers and clears the manager's trigger state.
 *
 * Calls cWorldTriggerManager::StopAllTriggers then cWorldTriggerManager::ResetStates.
 */
void cWorldTriggerManager::Reset()
{
    StopAllTriggers();
    ResetStates();
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", ResetStates__20cWorldTriggerManager);
#ifdef SKIP_ASM
/**
 * Clears the world trigger manager's tracking state.
 *
 * Sets +0x324 and +0x330 to 0 and +0x328 and +0x32C to -1.
 */
void cWorldTriggerManager::ResetStates()
{
    mLastHitObjectResult = 0;
    mNumHitObjects = 0;
    mLastHitObject = -1;
    mLastHitObjectChecked = -1;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", SwapTrigger__20cWorldTriggerManageri);
#ifdef SKIP_ASM
/**
 * Returns whether a world trigger is a swap trigger (kSwapTriggerBank from an eTriggerToPatchCheck_Swap TriggerToPatch
 * lookup).
 *
 * As in cWorldTriggerInstance::CrowdTrigger, an unresolved advanced trigger leaves bank uninitialised. No caller found.
 *
 * @param trigger  the trigger number
 * @return true for a swap trigger
 */
bool cWorldTriggerManager::SwapTrigger(int trigger)
{
    int bank;
    int patch;
    int noAudio;
    TriggerToPatch(trigger, bank, patch, &noAudio, 0, eTriggerToPatchCheck_Swap);
    return bank == kSwapTriggerBank;
}
#endif
//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", MonitorTriggers__20cWorldTriggerManagerii);
#ifdef SKIP_ASM
/**
 * Turns world trigger monitoring on or off (+0x334), or with delay asks the audio system to turn it on later.
 *
 * With enable and delay both set it calls cSSXAudio::DelayMonitorTriggers, whose callback cSSXAudio::HandleDelayMonitorTriggers calls back with
 * (1, 0) after 250 ms.
 *
 * @param enable  nonzero to monitor triggers
 * @param delay  nonzero to enable after a delay
 */
void cWorldTriggerManager::MonitorTriggers(int enable, int delay)
{
    if (enable == 0 || delay == 0) {
        mMonitorTriggers = enable;
        return;
    }
    cAudioInterface::bxAudio()->DelayMonitorTriggers();
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", SyncToAnimationTrigger__20cWorldTriggerManagerUi);
#ifdef SKIP_ASM
/**
 * Returns whether trigger i syncs to its object's animation: its m_SyncToAnimation is set (never for i < 2).
 *
 * @param i  the trigger number
 * @return true for a sync-to-animation trigger
 */
bool cWorldTriggerManager::SyncToAnimationTrigger(unsigned int i)
{
    if (i < 2) {
        return false;
    }
    tTriggerTypePointer* refs = m_aTriggerInfo;
    return refs[i].m_pTriggerTypeStruct->m_SyncToAnimation == true;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", ObjectRefFirstFrame__20cWorldTriggerManageriP21cWorldTriggerInstance);
#ifdef SKIP_ASM
/**
 * Returns whether an object's animation just restarted: the frame (virtual slot 30) went down and back up.
 *
 * Reads the frame of the record's active node (m_pActiveNode->getAnimFrame()), compares it with the instance's
 * m_iLastAnimFrame, returns 1 when the previous update saw a decrease (m_bLastAnimFrameDecrease) and this one does not,
 * then stores both. Returns 0 when the record has no active node.
 *
 * @param objectRef  the object reference (its instance record, as an int handle)
 * @param state  the world trigger instance holding the last frame
 * @return 1 on the first frame, else 0
 */
int cWorldTriggerManager::ObjectRefFirstFrame(int objectRef, cWorldTriggerInstance* state)
{
    // ORIGINAL-PTR: On Tour's ObjectRefFirstFrame(int ObjectRef, cWorldTriggerInstance* Inst) takes the object as the
    // int handle cWorldTriggerInstance::m_iObjectRef holds (On Tour GetObjectRef() returns int).
    cInstanceNode* obj = ((tInstanceRecord*)objectRef)->m_pActiveNode;
    if (obj == 0) {
        return 0;
    }
    float prev = state->m_iLastAnimFrame;
    float cur = obj->getAnimFrame();
    int below = cur < prev;
    int triggered = state->m_bLastAnimFrameDecrease != 0 && !below;
    state->m_iLastAnimFrame = cur;
    state->m_bLastAnimFrameDecrease = below;
    return triggered;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", DuckAmbientAudioTrigger__20cWorldTriggerManagerUi);
#ifdef SKIP_ASM
/**
 * Returns whether trigger idx ducks ambient audio: its m_DuckAmbientAudio is set (never for idx < 2).
 *
 * No caller found.
 *
 * @param idx  the trigger number
 * @return true when the trigger ducks ambient audio
 */
bool cWorldTriggerManager::DuckAmbientAudioTrigger(unsigned int idx)
{
    if (idx < 2U) {
        return false;
    }
    return (m_aTriggerInfo[idx].m_pTriggerTypeStruct)->m_DuckAmbientAudio == true;
}
#endif

//100%
INCLUDE_ASM("sound/icepick/worldtriggermanager", TouchAllUsed__20cWorldTriggerManager);
#ifdef SKIP_ASM
/**
 * Marks every in-use world trigger instance touched (+0x34) so the next update keeps them all.
 *
 * Called by cSSXAudio::ResumeSFX.
 */
void cWorldTriggerManager::TouchAllUsed()
{
    for (int i = 0; i < 40; i++) {
        if (m_aWorldTriggerInstances[i].m_bInUse == true) {
            m_aWorldTriggerInstances[i].m_bTouch = 1;
        }
    }
}
#endif
