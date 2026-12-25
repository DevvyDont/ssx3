#include "common.h"
#include "ealib/snd.h"
#include "vtable.h"
#include "sound/ssxaudio.h"
#include "sound/songinstance.h"
#include "sound/soundsys.h"
#include "ai/rider.h"           // host build: cSpeechSys::ApplyRequest reads the request's rider
#include "sound/ps2soundman.h"
#include "sound/bankmonitor.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

// The cSoundSys-in-cMonitor vtable (only this unit stores it: cMonitor's constructor and destructor); here rather than
// in sound/bankmonitor.h, which would put an undefined reference to it in every includer.
RETAIL_VTABLE_ALIAS("_vt$8cMonitor$9cSoundSys", "cMonitor_cSoundSys_vtbl")

//100%
INCLUDE_ASM("sound/monitor", __16cMonitorInstance);
#ifdef SKIP_ASM
/**
 * Constructs a cMonitorInstance: mEnabled = 0, mCountReset = -1 (free).
 *
 * cMonitor_cMonitor runs it on each of its 48 mMonitorInstance entries.
 */
cMonitorInstance::cMonitorInstance()
{
    mEnabled = 0;
    mCountReset = cMonitorInstance::kFree;
}

// The constructor's symbol as a free function: cMonitor_cMonitor (below) calls it under this name on each slot.
void* cMonitorInstance_cMonitorInstance(void* self) __asm__("__16cMonitorInstance");
#endif

//100%
INCLUDE_ASM("sound/monitor", _$_16cMonitorInstance);
#ifdef SKIP_ASM
/**
 * Destroys a cMonitorInstance (g++ 2.95 destructor): nothing to clean up; frees the object when bit 0 of flags is set.
 *
 * _$_8cMonitor calls it with 0 on each of its 48 mMonitorInstance entries.
 */
cMonitorInstance::~cMonitorInstance()
{
}
#endif

//100%
INCLUDE_ASM("sound/monitor", cMonitorInstance_Create);
#ifdef SKIP_ASM
extern "C" void Reset__16cMonitorInstance(cMonitorInstance*);


/**
 * Sets up a monitor instance: a callback to run every @p Freq ms with up to five values.
 *
 * Resets the instance, sets the countdown, stores the callback (an 8-byte member-function pointer) and the
 * values, then enables it (cMonitorInstance::Enable, probably Enable).
 *
 * @param Freq   period of the callback in milliseconds (On Tour Freq)
 * @param CallbackFn  the callback, a member-function pointer (On Tour CallbackFn)
 * @param Ptr    pointer value for the callback (mPtr, On Tour Ptr)
 * @param Data1    first data word (mData1)
 * @param Data2    second data word (mData2)
 * @param Data3    third data word (mData3)
 * @param Data4    fourth data word (mData4)
 */
void cMonitorInstance::Create(int Freq, tMonitorCallback CallbackFn, void* Ptr, int Data1, int Data2, int Data3,
                              int Data4)
{
    Reset();
    CountReset(Freq);
    mCallback = CallbackFn;
    mPtr = Ptr;
    mData1 = Data1;
    mData2 = Data2;
    mData3 = Data3;
    mData4 = Data4;
    this->Enable();
}
#endif

//100%
INCLUDE_ASM("sound/monitor", IsFree__16cMonitorInstance);
#ifdef SKIP_ASM
/**
 * Tells whether a monitor instance is unused (its reset count is kFree).
 *
 * @return true when free, otherwise false
 */
bool cMonitorInstance::IsFree()
{
    return mCountReset == kFree;
}
#endif

//100%
INCLUDE_ASM("sound/monitor", Reset__16cMonitorInstance);
#ifdef SKIP_ASM
/**
 * Frees a monitor instance: disables it (cMonitorInstance::Disable, probably Disable) and sets its reset count to
 * kFree.
 */
void cMonitorInstance::Reset()
{
    Disable();
    CountReset(kFree);
}
#endif

//100%
INCLUDE_ASM("sound/monitor", CountReset__16cMonitorInstancei);
#ifdef SKIP_ASM
/**
 * Sets a monitor instance's period: mCountReset and mCountdown both become periodMs.
 *
 * cMonitorInstance_Create calls it with its Freq argument, cMonitorInstance::Reset with -1 (which marks the instance
 * free).
 *
 * @param periodMs  the callback period in ms, or -1 to free the instance
 */
void cMonitorInstance::CountReset(int periodMs)
{
    mCountReset = periodMs;
    mCountdown = periodMs;
}
#endif

//100%
INCLUDE_ASM("sound/monitor", Enable__16cMonitorInstance);
#ifdef SKIP_ASM
/**
 * Enables a monitor instance (mEnabled = 1).
 *
 * cMonitorInstance_Create calls it last.
 */
void cMonitorInstance::Enable()
{
    this->mEnabled = 1;
}
#endif

//100%
INCLUDE_ASM("sound/monitor", Disable__16cMonitorInstance);
#ifdef SKIP_ASM
/**
 * Disables a monitor instance (mEnabled = 0).
 *
 * cMonitorInstance::Reset calls it before marking the instance free.
 */
void cMonitorInstance::Disable()
{
    mEnabled = 0;
}
#endif

//100%
INCLUDE_ASM("sound/monitor", Tick100Hz__8cMonitor);
#ifdef SKIP_ASM
extern "C" void Tick100Hz__8cMonitor();
// The polymorphic view cMonitor_cMonitor below casts through (cMonitor itself is real now).
class cMonitor_Tick100Hz_cObj {
public:
    char data[0x8D8];
    virtual void MONITOR_Update();  // slot 1: cMonitor_vtbl holds cMonitor::MONITOR_Update there
};


/**
 * The sound driver's 100 Hz tick for the monitor: calls the current monitor's virtual slot 1
 * (cMonitor::MONITOR_Update).
 *
 * A real virtual call through gMonitor's vptr (+0x8D8). cMonitor_MONITOR_BeginMonitoring registers it with
 * SNDSYS_add100hzclient and _$_8cMonitor removes it.
 */
void cMonitor::Tick100Hz()
{
    gMonitor->MONITOR_Update();
}
#endif

//100%
INCLUDE_ASM("sound/monitor", cMonitor_cMonitor);
#ifdef SKIP_ASM
cMonitor::cMonitor(int audioMode)
    : cSoundSys(audioMode), cSndPlayOpts(audioMode), mCounter(0), mLastCounter(0), mReEntryCheck(0)
{
    gMonitor = this;
}
#endif

//100%
INCLUDE_ASM("sound/monitor", _$_8cMonitor);
#ifdef SKIP_ASM
void SNDSYS_remove100hzclient_view(void (*client)()) __asm__("SNDSYS_remove100hzclient");

/**
 * Destroys the sound monitor: removes its timer callback (cMonitor::Tick100Hz) and clears gMonitor.
 *
 * C++ then destroys its 48 instances (last first), its play-options part and, in a complete object, the cSoundSys
 * virtual base.
 */
cMonitor::~cMonitor()
{
    SNDSYS_remove100hzclient_view(Tick100Hz__8cMonitor);
    gMonitor = 0;
}
#endif


//98.75%
INCLUDE_ASM("sound/monitor", cMonitor_MONITOR_BeginMonitoring__FPv);
#ifdef SKIP_ASM
/**
 * Starts the bank monitor's periodic update by registering cMonitor::Tick100Hz as a sound-system client.
 *
 * cMonitor::Tick100Hz forwards to gMonitor's first virtual method; SNDSYS_add100hzclient (On Tour SNDSYS_add100hzclient) adds it to
 * the sound library's 100 Hz client list when the library's enable flag is set. The object pointer is not used.
 */
void cMonitor::MONITOR_BeginMonitoring()
{
    SNDSYS_add100hzclient((void (*)(void))Tick100Hz__8cMonitor);
}
#endif

//100%
INCLUDE_ASM("sound/monitor", MONITOR_Update__8cMonitor);
#ifdef SKIP_ASM
/**
 * Counts one monitor tick (mCounter), unless the monitor is paused.
 */
void cMonitor::MONITOR_Update()
{
    if (mPaused == 0) {
        mCounter += 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/monitor", MONITOR_GetFreeInstance__8cMonitori);
#ifdef SKIP_ASM
/**
 * Finds a free monitor instance, skipping some free ones.
 *
 * @param n  which free instance to return: 1 for the first (On Tour Count)
 * @return the instance index, or -1 if there are not that many free
 */
int cMonitor::MONITOR_GetFreeInstance(int n)
{
    for (int i = 0; i < 48; i++) {
        if (mMonitorInstance[i].IsFree() != 0) {
            if (--n == 0) {
                return i;
            }
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/monitor", cMonitor_MONITOR_Create);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Starts a timed monitor callback: claims a free cMonitorInstance and fills it; returns its index or -1.
 *
 * Increments mReEntryCheck around the search, passes the new count to cMonitor::MONITOR_GetFreeInstance and, for a free
 * index, calls cMonitorInstance_Create on mMonitorInstance[index] with all the arguments. The callback is a pointer to
 * a cController member (such as &cSSXAudio::PostMusicRequest); the instance calls it every freq ms while it is
 * enabled. The audio code uses it for delayed music changes, fades and checks.
 *
 * @param Freq        the callback period in ms
 * @param CallbackFn  the callback (8-byte pointer to member function)
 * @param Ptr         mPtr of the instance
 * @param Data1       mData1 (the callbacks read it as their argument)
 * @param Data2       mData2
 * @param Data3       mData3
 * @param Data4       mData4
 * @return the index of the new instance in mMonitorInstance, or a negative value when none is free
 */
int cMonitor::MONITOR_Create(int Freq, tMonitorCallback CallbackFn, void* Ptr, int Data1, int Data2, int Data3,
                             int Data4)
{
    mReEntryCheck = mReEntryCheck + 1;
    int idx = MONITOR_GetFreeInstance(mReEntryCheck);
    if (idx >= 0) {
        mMonitorInstance[idx].Create(Freq, CallbackFn, Ptr, Data1, Data2, Data3, Data4);
    }
    mReEntryCheck = mReEntryCheck - 1;
    return idx;
}
#endif

//100%
INCLUDE_ASM("sound/monitor", MONITOR_Destroy__8cMonitori);
#ifdef SKIP_ASM
/**
 * Resets monitor instance @p idx (mMonitorInstance[idx]) with cMonitorInstance::Reset.
 *
 * @param idx  the instance (On Tour int Index)
 */
void cMonitor::MONITOR_Destroy(int idx)
{
    mMonitorInstance[idx].Reset();
}
#endif

//100%
INCLUDE_ASM("sound/monitor", MONITOR_DestroyAll__8cMonitor);
#ifdef SKIP_ASM
/**
 * Resets all 48 of the monitor's timed callbacks (cMonitorInstance::Reset on each mMonitorInstance).
 *
 * The audio system calls it on the cBankMonitor of the shared cBankManager when it purges or shuts down.
 */
void cMonitor::MONITOR_DestroyAll()
{
    char* instance = (char*)&mMonitorInstance;
    int i;
    for (i = 47; i >= 0; i--) {
        ((cMonitorInstance*)instance)->Reset();
        instance += 0x2C;
    }
}
#endif

//100%
INCLUDE_ASM("sound/monitor", cMonitor_MONITOR_DestroyAll1);
#ifdef SKIP_ASM
static inline int monitorCallbackMatches(cMonitorInstance* e, tMonitorCallback k)
{
    return k == e->mCallback;
}

// Release-build assert: expands to an empty do { } while (0). Its loop notes keep GCC from reversing the
// slot loop into a count-down, as in the target.
#define ASSERT_DDE0(cond) do { } while (0)

/**
 * Resets every one of the monitor's 48 timed callbacks whose callback is the given pointer to member function.
 *
 * An instance matches when its mCallback has the same index and the same vtable offset (virtual) or function word.
 * Callers use it to cancel pending callbacks such as the music system's overlay callbacks (cMusicSys::StopSong) and the
 * audio system's delayed music events (cSSXAudio::PostMusicRequest ...).
 *
 * @param callback  the callback to cancel (8-byte pointer to member function)
 */
void cMonitor::MONITOR_DestroyAll(tMonitorCallback callback)
{
    for (int i = 0; i < 48; i++) {
        if (monitorCallbackMatches(&mMonitorInstance[i], callback)) {
            mMonitorInstance[i].Reset();
        }
        ASSERT_DDE0(i < 48);
    }
}
#endif
