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
INCLUDE_ASM("sound/monitor", cMonitorInstance_cMonitorInstance__FPv);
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
void* cMonitorInstance_cMonitorInstance(void* self) __asm__("cMonitorInstance_cMonitorInstance__FPv");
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
extern "C" void cMonitorInstance_Reset(cMonitorInstance*);


/**
 * Sets up a monitor instance: a callback to run every @p Freq ms with up to five values.
 *
 * Resets the instance, sets the countdown, stores the callback (an 8-byte member-function pointer) and the
 * values, then enables it (cMonitorInstance_Enable, probably Enable).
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
INCLUDE_ASM("sound/monitor", cMonitorInstance_IsFree);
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
INCLUDE_ASM("sound/monitor", cMonitorInstance_Reset);
#ifdef SKIP_ASM
/**
 * Frees a monitor instance: disables it (cMonitorInstance_Disable, probably Disable) and sets its reset count to kFree.
 */
void cMonitorInstance::Reset()
{
    Disable();
    CountReset(kFree);
}
#endif

//100%
INCLUDE_ASM("sound/monitor", cMonitorInstance_CountReset__FPvi);
#ifdef SKIP_ASM
/**
 * Sets a monitor instance's period: mCountReset and mCountdown both become periodMs.
 *
 * cMonitorInstance_Create calls it with its Freq argument, cMonitorInstance_Reset with -1 (which marks the instance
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
INCLUDE_ASM("sound/monitor", cMonitorInstance_Enable__FPv);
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
INCLUDE_ASM("sound/monitor", cMonitorInstance_Disable__FPv);
#ifdef SKIP_ASM
/**
 * Disables a monitor instance (mEnabled = 0).
 *
 * cMonitorInstance_Reset calls it before marking the instance free.
 */
void cMonitorInstance::Disable()
{
    mEnabled = 0;
}
#endif

//100%
INCLUDE_ASM("sound/monitor", cMonitor_Tick100Hz);
#ifdef SKIP_ASM
extern "C" void cMonitor_Tick100Hz();
// The polymorphic view cMonitor_cMonitor below casts through (cMonitor itself is real now).
class cMonitor_Tick100Hz_cObj {
public:
    char data[0x8D8];
    virtual void MONITOR_Update();  // slot 1: cMonitor_vtbl holds cMonitor_MONITOR_Update there
};


/**
 * The sound driver's 100 Hz tick for the monitor: calls the current monitor's virtual slot 1 (cMonitor_MONITOR_Update).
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
// FAKEMATCH: a per-function volatile view of fields 0x88/0x8C/0x90 orders the %hi(cMonitor_vtbl) lui after the 0x88 store; plain form 96.88%. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
#if RETAIL_VTABLES
extern "C" void* cSndPlayOpts_cSndPlayOpts(void* self, int inchrg, int heap);
extern "C" void* cSoundSys_cSoundSys(cSoundSys* self, int a);
extern void* cMonitor_vtbl[];

struct sBmVEntryD9C8 {
    short delta;
    short index;
    void* fn;
};
struct sBmVtblD9C8 {
    sBmVEntryD9C8 e[4];
} __attribute__((aligned(8)));
extern const sBmVtblD9C8 cMonitor_cSoundSys_vtbl;

struct sBmSlotD9C8 {
    char pad_0x0[0x2C];
};

// cMonitor as its ctor builds it; member names cMonitor's (sound/bankmonitor.h).
struct sSndPlayerD9C8 {
    char* vbase;                // 0x0
    char pad_0x4[0x88 - 0x4];
    volatile int mCounter;      // 0x88
    volatile int mLastCounter;  // 0x8C
    volatile int mReEntryCheck; // 0x90
    int mPaused;                // 0x94
    sBmSlotD9C8 slots[48];      // 0x98
    void** vtbl;                // 0x8D8
    char vb[0x4];               // 0x8DC
};

/**
 * Constructs the sound monitor: its play-options part, 48 timed callback instances, and the global gMonitor.
 *
 * When @p inchrg is set it also constructs the cSoundSys virtual base at +0x8DC. mCounter, mLastCounter and
 * mReEntryCheck start at 0.
 *
 * @param inchrg  nonzero when this object is complete and must construct its virtual base
 * @param heap    the audio mode passed to the bases (On Tour audioMode)
 * @return self
 */
extern "C" sSndPlayerD9C8* cMonitor_cMonitor(sSndPlayerD9C8* self, int inchrg, int heap)
{
    if (inchrg) {
        self->vbase = self->vb;
        cSoundSys_cSoundSys((cSoundSys*)self->vb, heap);
    }
    cSndPlayOpts_cSndPlayOpts(self, 0, heap);
    *(const sBmVtblD9C8**)(self->vbase + 4) = &cMonitor_cSoundSys_vtbl;
    if (!inchrg) {
        // PORT: g++ 2.95 virtual-base this-adjust fix-up (copied vtable on the stack), written out by hand.
        sBmVtblD9C8 vt = cMonitor_cSoundSys_vtbl;
        *(sBmVtblD9C8**)(self->vbase + 4) = &vt;
        char* base = self->vbase - 0x8DC;
        int thisAdjust = (char*)self - base;
        vt.e[1].delta = cMonitor_cSoundSys_vtbl.e[1].delta + thisAdjust;
    }
    self->mCounter = 0;
    self->mLastCounter = 0;
    self->vtbl = cMonitor_vtbl;
    self->mReEntryCheck = 0;
    {
        sBmSlotD9C8* slot = self->slots;
        for (int i = 47; i != -1; i--, slot++) cMonitorInstance_cMonitorInstance(slot);
    }
    gMonitor = (cMonitor*)((cMonitor_Tick100Hz_cObj*)self);
    return self;
}
#else
/**
 * Constructs the sound monitor: its play-options part, its 48 timed callback instances and the global gMonitor.
 *
 * In a complete cMonitor it also constructs the cSoundSys virtual base. mCounter, mLastCounter and mReEntryCheck
 * start at 0. Order: retail clears mCounter / mLastCounter before it constructs the instances; C++ constructs the
 * member array (cMonitorInstance's own constructor, 48 times) before this body. The instance constructors only set
 * their own fields, so the order changes nothing.
 *
 * @param audioMode  the audio mode passed to the bases (On Tour audioMode)
 */
cMonitor::cMonitor(int audioMode) : cSoundSys(audioMode), cSndPlayOpts(audioMode)
{
    mCounter = 0;
    mLastCounter = 0;
    mReEntryCheck = 0;
    gMonitor = this;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("sound/monitor", _$_8cMonitor);
#ifdef SKIP_ASM
void SNDSYS_remove100hzclient_view(void (*client)()) __asm__("SNDSYS_remove100hzclient");

/**
 * Destroys the sound monitor: removes its timer callback (cMonitor_Tick100Hz) and clears gMonitor.
 *
 * C++ then destroys its 48 instances (last first), its play-options part and, in a complete object, the cSoundSys
 * virtual base.
 */
cMonitor::~cMonitor()
{
    SNDSYS_remove100hzclient_view(cMonitor_Tick100Hz);
    gMonitor = 0;
}
#endif


//98.75%
INCLUDE_ASM("sound/monitor", cMonitor_MONITOR_BeginMonitoring__FPv);
#ifdef SKIP_ASM
/**
 * Starts the bank monitor's periodic update by registering cMonitor_Tick100Hz as a sound-system client.
 *
 * cMonitor_Tick100Hz forwards to gMonitor's first virtual method; SNDSYS_add100hzclient (On Tour SNDSYS_add100hzclient) adds it to
 * the sound library's 100 Hz client list when the library's enable flag is set. The object pointer is not used.
 */
void cMonitor::MONITOR_BeginMonitoring()
{
    SNDSYS_add100hzclient((void (*)(void))cMonitor_Tick100Hz);
}
#endif

//100%
INCLUDE_ASM("sound/monitor", cMonitor_MONITOR_Update);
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
INCLUDE_ASM("sound/monitor", cMonitor_MONITOR_GetFreeInstance);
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
 * Increments mReEntryCheck around the search, passes the new count to cMonitor_MONITOR_GetFreeInstance and, for a free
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
INCLUDE_ASM("sound/monitor", cMonitor_MONITOR_Destroy);
#ifdef SKIP_ASM
/**
 * Resets monitor instance @p idx (mMonitorInstance[idx]) with cMonitorInstance_Reset.
 *
 * @param idx  the instance (On Tour int Index)
 */
void cMonitor::MONITOR_Destroy(int idx)
{
    mMonitorInstance[idx].Reset();
}
#endif

//100%
INCLUDE_ASM("sound/monitor", cMonitor_MONITOR_DestroyAll);
#ifdef SKIP_ASM
/**
 * Resets all 48 of the monitor's timed callbacks (cMonitorInstance_Reset on each mMonitorInstance).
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
 * Callers use it to cancel pending callbacks such as the music system's overlay callbacks (cMusicSys_StopSong) and the
 * audio system's delayed music events (cSSXAudio_PostMusicRequest ...).
 *
 * @param callback  the callback to cancel (8-byte pointer to member function)
 */
void cMonitor::MONITOR_DestroyAll1(tMonitorCallback callback)
{
    for (int i = 0; i < 48; i++) {
        if (monitorCallbackMatches(&mMonitorInstance[i], callback)) {
            mMonitorInstance[i].Reset();
        }
        ASSERT_DDE0(i < 48);
    }
}
#endif
